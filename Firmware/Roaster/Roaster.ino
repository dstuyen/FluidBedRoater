#include <SPI.h>
#include <Adafruit_MAX31856.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiManager.h>        // W4: cài WiFi qua điện thoại (thư viện tzapu/WiFiManager)
#include <Preferences.h>        // W4: lưu IP tĩnh trong bộ nhớ ESP32
#include <ModbusIP_ESP8266.h>   // W3: Modbus TCP (thư viện modbus-esp8266, dùng được cho ESP32)


//==================================================
// PIN DEFINITIONS
//==================================================

// MAX31856

#define BT_CS 4
#define ET_CS 15
#define MAX_ET_SAFE 300.0f
#define MAX_BT_SAFE 250.0f
#define FAN_MIN_FOR_HEAT 5  // S4: quạt dưới mức này -> cấm heater (%)
#define ARTISAN_TIMEOUT_MS 6000UL   // mất lệnh Artisan qua 6 s -> tắt heater

// LED onboard

#define LED_PIN 2

// SSR

#define SSR_PIN 25

// HP Fan

#define FAN_PIN 26

//==================================================
// MAX31856
//==================================================

Adafruit_MAX31856 BT(BT_CS);
Adafruit_MAX31856 ET(ET_CS);

//==================================================
// MACHINE DATA
//==================================================

struct TempData
{
    float et;
    float bt;
    bool faultET;
    bool faultBT;
};

TempData temp = {0,0,false,false};

//==================================================
// TEMPERATURE OFFSETS
//==================================================

const float ET_OFFSET = 0.0;
const float BT_OFFSET = -0.0;

struct FanData
{
    uint8_t level;
};

// Fan Slider
FanData fan = {1};

enum HeaterMode
{
    HEATER_MANUAL,
    HEATER_AUTO
};

struct HeaterData
{
    int target;                       // ET target (°C)
    int pendingTarget;               // waiting target from UI
    bool targetPending;              // waiting apply
    unsigned long targetUpdateTime;  // last HEAT command    
    bool request;                   // Heater request (ON/OFF logic)
    bool output;                    // SSR output (thực tế)
    uint8_t power;                  // Heater power (%), sẽ dùng ở F08
    HeaterMode mode;
    uint8_t manualPower;
    unsigned long windowStart;
    unsigned int windowSize;
};

// Heater Slider (0 = Heater OFF)
HeaterData heater =
{
    0,                  // target
    0,                  // waiting target from UI
    false,              // waiting apply
    0,                  // last HEAT command
    false,              // request
    false,              // output
    0,                  // power
    HEATER_MANUAL,      // mode
    0,                  // manualPower
    0,                  // windowStart
    1000                // windowSize
};


struct PIDData
{
    float kp;          // Proportional gain
    float ki;          // Integral gain
    float kd;          // Derivative gain

    float error;
    float lastError;

    float integral;
    float integralLimit;
    float derivative;

    float pTerm;
    float iTerm;
    float dTerm;

    float output;

    unsigned long lastUpdate;
    unsigned int period;

    float dt;
};

PIDData pid =
{
    0,      // kp
    0,      // ki
    0,      // kd

    0,      // error
    0,      // lastError

    0,      // integral
    500,    // integralLimit
    0,      // derivative

    0,      // pTerm
    0,      // iTerm
    0,      // dTerm

    0,      // output

    0,      // lastUpdate

    200,     // period (ms)

    0.0f    // dt
};



//==================================================
// MACHINE STATE
//==================================================

enum RoastState
{
  IDLE,
  READY,
  PREHEAT,
  ROAST,
  COOLING
};

RoastState roastState = READY;

// Roast timing
bool roastRunning = false;

//==================================================
// TIMERS
//==================================================
static unsigned long lastRead = 0;
unsigned long lastSensorUpdate = 0;
unsigned long artisanReadCount = 0;
unsigned long lastArtisanCmd = 0;
unsigned long lastWifiCheck = 0;   // W1
unsigned long lastUsbCmd = 0;      // W1b: lệnh gần nhất nhận qua USB
unsigned long lastTcpCmd = 0;      // W2: lệnh gần nhất nhận qua WiFi (TCP)

//==================================================
// HEATER
//==================================================
bool etFault=false;
bool btFault=false;
bool heaterFaultLatch = false;  //false = normal, true  = error → off heater, click RESET → heaterFaultLatch = false

//==================================================
// WIFI
//==================================================
WebServer server(80);

//==================================================
// W4: CÀI WIFI QUA ĐIỆN THOẠI (WiFiManager)
//==================================================
// Tên mạng, mật khẩu WiFi nhà: lưu trong bộ nhớ ESP32 (không nằm trong code)
// IP tĩnh: lưu trong bộ nhớ ESP32 (Preferences), sửa được trên trang cài đặt
#define SETUP_AP_NAME      "ESP32-WIFI"      // WiFi riêng của ESP32 khi cần cài đặt (không mật khẩu)
#define PORTAL_TIMEOUT_S   180               // trang cài đặt mở tối đa 3 phút
#define WIFI_CONNECT_S     15                // chờ vào WiFi lúc khởi động (như W1)

WiFiManager wm;
Preferences prefs;

IPAddress netIP (192, 168, 1, 250);          // giá trị mặc định
IPAddress netGW (192, 168, 1, 1);
IPAddress netSN (255, 255, 255, 0);
IPAddress netDNS(8, 8, 8, 8);

// Trang cài đặt dùng sẵn 4 ô Static IP / gateway / Subnet / DNS của WiFiManager
// (điền sẵn giá trị đang lưu). Không thêm ô riêng để tránh trùng.

bool portalRequest  = false;   // bấm "Đổi WiFi" trên Dashboard
bool restartPending = false;   // đã lưu WiFi mới -> khởi động lại
bool webStarted     = false;   // Dashboard (cổng 80) đang chạy

//==================================================
// W2: ARTISAN QUA WIFI (TCP, giữ nguyên giao thức TC4)
//==================================================
#define TCP_PORT        8888
#define USB_PRIORITY_MS 5000UL   // có lệnh USB trong 5 s gần nhất -> USB được ưu tiên

WiFiServer tcpServer(TCP_PORT);
WiFiClient tcpClient;
String     tcpBuf = "";
unsigned long tcpConnects = 0;   // số lần Artisan kết nối qua TCP (theo dõi rớt mạng)

//==================================================
// W3: MODBUS TCP (cổng 502) - Artisan kết nối qua WiFi
//==================================================
// Thanh ghi Holding (Artisan đọc bằng function 3, ghi bằng function 6)
// --- Artisan ĐỌC (giá trị x10 = 1 số lẻ; có dấu = signed) ---
// Thứ tự 2..7 khớp cặp Extra Device đang có trong Artisan:
//   (PID SV, I Term) - (PID Error, Fan) - (%Heater Power, P Term)
#define MB_ET      0    // ET x10
#define MB_BT      1    // BT x10
#define MB_SV      2    // PID SV (°C)
#define MB_ITERM   3    // I Term x10 (signed)
#define MB_ERR     4    // PID Error x10 (signed)
#define MB_FAN     5    // Fan (%)
#define MB_POWER   6    // %Heater Power
#define MB_PTERM   7    // P Term x10 (signed)
#define MB_READ_N  8
// --- Artisan GHI ---
#define MB_W_HEAT  100  // = lệnh HEAT;n
#define MB_W_FAN   101  // = lệnh FAN;n
#define MB_W_CMD   102  // 1 ON, 2 OFF, 3 CHARGE, 4 DROP, 5 COOL END, 6 RESET
#define MB_WRITE_N 3

ModbusIP mb;
unsigned long mbWrites = 0;      // số lệnh ghi Modbus đã nhận (theo dõi)

// Nơi "trả lời" cho lệnh đến từ Modbus (Modbus tự trả lời, không in gì)
class NullPrint : public Print
{
  public:
    size_t write(uint8_t) override { return 1; }
};
NullPrint mbNullOut;


const char* stateName(RoastState s){
 switch(s){
  case IDLE:return "IDLE";
  case READY:return "READY";
  case PREHEAT:return "PREHEAT";
  case ROAST:return "ROAST";
  case COOLING:return "COOLING";
  default:return "?";
 }
}

// W3: khai báo trước (định nghĩa ở phần xử lý lệnh Artisan)
void handleArtisanCommand(String msg, Print &out);

//------------------------------------------
// W3: đổi số thực sang thanh ghi 16 bit có dấu
//------------------------------------------
uint16_t mbS16(float x)
{
  long v = lroundf(x);
  if (v >  32767) v =  32767;
  if (v < -32768) v = -32768;
  return (uint16_t)(int16_t)v;
}

//------------------------------------------
// W3: cập nhật thanh ghi đọc (cùng dữ liệu với lệnh READ)
//------------------------------------------
void updateModbusRegs()
{
  mb.Hreg(MB_ET,    mbS16(temp.et * 10.0f));
  mb.Hreg(MB_BT,    mbS16(temp.bt * 10.0f));
  mb.Hreg(MB_POWER, heater.power);
  mb.Hreg(MB_SV,    mbS16(heater.target));
  mb.Hreg(MB_FAN,   fan.level);
  mb.Hreg(MB_ERR,   mbS16((heater.target - temp.et) * 10.0f));
  mb.Hreg(MB_ITERM, mbS16(pid.iTerm * 10.0f));
  mb.Hreg(MB_PTERM, mbS16(pid.pTerm * 10.0f));
}

//------------------------------------------
// W3: Artisan ĐỌC thanh ghi -> giữ khóa S3 (như lệnh READ)
//------------------------------------------
uint16_t cbModbusRead(TRegister* reg, uint16_t val)
{
  lastTcpCmd = millis();
  if (millis() - lastUsbCmd >= USB_PRIORITY_MS)   // USB không hoạt động
    lastArtisanCmd = millis();                    // S3
  return val;
}

//------------------------------------------
// W3: Artisan GHI thanh ghi -> đổi thành đúng lệnh TC4 cũ
//     rồi xử lý bằng cùng hàm handleArtisanCommand()
//------------------------------------------
uint16_t cbModbusWrite(TRegister* reg, uint16_t val)
{
  lastTcpCmd = millis();
  mbWrites++;

  if (millis() - lastUsbCmd < USB_PRIORITY_MS)    // ưu tiên USB: bỏ qua
    return val;

  String cmd = "";
  uint16_t addr = reg->address.address;

  if (addr == MB_W_HEAT)      cmd = "HEAT;" + String(val);
  else if (addr == MB_W_FAN)  cmd = "FAN;"  + String(val);
  else if (addr == MB_W_CMD)
  {
    switch (val)
    {
      case 1: cmd = "ON";       break;
      case 2: cmd = "OFF";      break;
      case 3: cmd = "CHARGE";   break;
      case 4: cmd = "DROP";     break;
      case 5: cmd = "COOL END"; break;
      case 6: cmd = "RESET";    break;
      default: break;
    }
  }

  if (cmd.length() > 0)
    handleArtisanCommand(cmd, mbNullOut);

  return val;
}

// W2: kênh Artisan đang điều khiển
const char* artisanLink()
{
    if (millis() - lastUsbCmd < USB_PRIORITY_MS) return "USB";
    if (millis() - lastTcpCmd < USB_PRIORITY_MS) return "WIFI";
    return "NONE";
}

//------------------------------------------
// W4: đọc / lưu IP tĩnh trong bộ nhớ ESP32
//------------------------------------------
void loadNetConfig()
{
  prefs.begin("net", true);
  netIP.fromString(prefs.getString("ip",  "192.168.1.250"));
  netGW.fromString(prefs.getString("gw",  "192.168.1.1"));
  netSN.fromString(prefs.getString("sn",  "255.255.255.0"));
  netDNS.fromString(prefs.getString("dns","8.8.8.8"));
  prefs.end();
}

// Gọi sau khi bấm Save và ESP32 đã vào được WiFi mới:
// lưu IP thực tế đang dùng (chính là giá trị trong các ô Static IP...)
void saveNetConfig()
{
  prefs.begin("net", false);
  prefs.putString("ip",  WiFi.localIP().toString());
  prefs.putString("gw",  WiFi.gatewayIP().toString());
  prefs.putString("sn",  WiFi.subnetMask().toString());
  prefs.putString("dns", WiFi.dnsIP().toString());
  prefs.end();
}

// Dashboard: nút "Đổi WiFi"
void handleWifiSetup()
{
  if (roastState == PREHEAT || roastState == ROAST)
  {
    server.send(200, "text/plain", "Dang rang - khong mo cai dat WiFi.");
    return;
  }
  portalRequest = true;
  server.send(200, "text/plain",
    "Da mo WiFi '" SETUP_AP_NAME "' trong 3 phut. Ket noi vao de cai dat. Dashboard tam thoi mat ket noi.");
}

void handleMode()
{
    if(server.hasArg("value"))
    {
        String value = server.arg("value");
        
        if(value == "MANUAL")
        {
            heater.mode = HEATER_MANUAL;

            heater.manualPower = 0;
            heater.power = 0;
            heater.target = 0;
        }
        else if(value == "AUTO")
        {
            heater.mode = HEATER_AUTO;

            heater.power = 0;

            pid.integral = 0;
            pid.lastError = 0;
            pid.lastUpdate = millis();            
        }
    }

    server.send(200,"text/plain","OK");
}

void handleJson()
{
 String j="{";
 String dbg = "";
 j+="\"state\":\""+String(stateName(roastState))+"\",";
 j+="\"et\":"+String(temp.et,1)+",";
 j+="\"bt\":"+String(temp.bt,1)+",";
 j+="\"target\":"+String(heater.target)+",";
 j+="\"fan\":"+String(fan.level)+",";
 j+="\"power\":"+String(heater.power)+",";
 j += "\"mode\":\"" + String(heater.mode == HEATER_MANUAL ? "MANUAL" : "AUTO") + "\",";
 j+="\"pterm\":"+String(pid.pTerm,1)+",";
 j+="\"iterm\":"+String(pid.iTerm,1)+",";
 j+="\"req\":\""+String(heater.request?"ON":"OFF")+"\",";
 j+="\"out\":\""+String(heater.output?"ON":"OFF")+"\",";
 j += "\"integral\":" + String(pid.integral, 2) + ",";
 j += "\"faultET\":" + String(etFault ? 1 : 0) + ",";            // thêm cờ lỗi vào /json
 j += "\"faultBT\":" + String(btFault ? 1 : 0) + ",";            // thêm cờ lỗi vào /json
 j += "\"latch\":" + String(heaterFaultLatch ? 1 : 0) + ",";     // thêm cờ lỗi vào /json
 j += "\"link\":\"" + String(artisanLink()) + "\",";                // W2: kênh Artisan đang dùng
 j += "\"tcp\":" + String(tcpClient.connected() ? 1 : 0) + ",";      // W2: có máy kết nối TCP
 j += "\"tcpConnects\":" + String(tcpConnects) + ",";                // W2: số lần kết nối TCP
 j += "\"mbWrites\":" + String(mbWrites) + ",";                      // W3: số lệnh ghi Modbus
 j += "\"ssid\":\"" + WiFi.SSID() + "\",";                           // W4: mạng WiFi đang dùng

  dbg += "ERR:";
  dbg += String(pid.error,1);

  dbg += " | OUT:";
  dbg += String(pid.output,1);

  dbg += " | DT:";
  dbg += String(pid.dt,3);

  dbg += " | IMAX:";
  dbg += String(pid.integralLimit,0);

  dbg += " | READ:";
  dbg += String(artisanReadCount);

 j += "\"dbg\":\"" + dbg + "\",";
 j+="\"rssi\":"+String(WiFi.RSSI())+",";
 j+="\"uptime\":"+String(millis()/1000);
 j+="}";
 server.send(200,"application/json",j);
}

void handleRoot(){
 String h=R"rawliteral(
<!DOCTYPE html><html><head><meta charset='utf-8'>
<title>Fluid Bed Roaster</title>
<style>
body{font-family:Arial,Helvetica,sans-serif;background:#f4f6f8;margin:0;padding:20px}
.card{max-width:460px;margin:auto;background:#fff;border-radius:12px;box-shadow:0 2px 10px rgba(0,0,0,.15);padding:20px}
h2{margin-top:0;color:#1f2937}
table{width:100%;border-collapse:collapse}
td{padding:10px;border-bottom:1px solid #e5e7eb}
td:first-child{font-weight:bold;color:#374151}
.value{text-align:right;font-weight:bold}
.big{font-size:28px}
.on{color:#d32f2f}
.off{color:#666}
.state{color:#1976d2}
.bar{width:180px;height:12px;background:#e5e7eb;border-radius:6px;overflow:hidden;display:inline-block;vertical-align:middle}.fill{height:100%;width:0%;background:#22c55e;transition:width .3s,background .3s}
.small{font-size:12px;color:#666}
</style>
</head><body>
<div class='card'><h2>☕ dst Fluid Bed Roaster</h2><div style='display:flex;justify-content:space-around;margin:18px 0'><div><div style='font-size:13px;color:#666'>ET</div><div id='et' class='big' style='color:#d32f2f'></div></div><div><div style='font-size:13px;color:#666'>BT</div><div id='bt' class='big' style='color:#1565c0'></div></div></div><table>
<div id='dbg' style='font-family:Consolas; font-size:12px; color:#666; margin-bottom:12px'> Waiting... </div>
<tr><td>State</td><td class='value state' id='state'></td></tr>
<tr><td>Mode</td><td class='value' id='mode'></td></tr>
<tr><td>Target ET</td><td class='value' id='target'></td></tr>
<tr><td>Heater Request</td><td class='value' id='req'></td></tr>
<tr><td>SSR Output</td><td class='value' id='out'></td></tr>
<tr><td>Heater Power</td><td class='value' id='power'></td></tr>
<tr><td>P Term</td><td class='value' id='pterm'></td></tr>
<tr><td>I Term</td><td class='value' id='iterm'></td></tr>
<tr>
  <td>Fan Level</td>
  <td class='value'>
    <span id='fanpct'>0 %</span><br>
    <div class='bar'><div id='fanfill' class='fill'></div></div>
  </td>
</tr>
<tr><td>PWM Window</td><td>1000 ms</td></tr>
<tr><td>Artisan Link</td><td class='value' id='link'></td></tr>
<tr><td>WiFi</td><td class='value' id='ssid'></td></tr>
<tr><td>WiFi RSSI</td><td class='value' id='rssi'></td></tr>
<tr><td>Uptime</td><td class='value' id='uptime'></td></tr>
<tr><td>Status</td><td class='value' id='conn'>Connecting...</td></tr>
<tr><td>Last Update</td><td class='value' id='last'>--:--:--</td></tr>
</table>
<div style='margin-top:18px'>
<b>Control Mode</b><br><br>
<button id='btnManual'
style='width:120px;height:40px;font-size:16px'>
MANUAL
</button>
<button id='btnAuto'
style='width:120px;height:40px;font-size:16px;margin-left:10px'>
AUTO
</button>
</div>
<div style='margin-top:18px'>
<button id='btnWifi' style='width:250px;height:36px;font-size:14px'>Đổi WiFi (mở ESP32-WIFI)</button>
</div>
<div style='margin-top:12px;color:#666;font-size:12px'>AJAX refresh: 500 ms</div></div><script>

async function upd(){

  try{

    let r = await fetch('/json',{cache:"no-store"});
    if(!r.ok) throw new Error("HTTP");

    let d = await r.json();

    document.getElementById("conn").innerHTML="🟢 Connected";
    document.getElementById("conn").style.color="#16a34a";
    document.getElementById("last").innerHTML=new Date().toLocaleTimeString();

    document.getElementById("state").innerHTML=
      '<span style="padding:4px 10px;border-radius:12px;background:'+
      (d.state=="ROAST"?"#ff9800":
       d.state=="PREHEAT"?"#2196f3":
       d.state=="COOLING"?"#8e24aa":"#4caf50")+
      ';color:white">'+d.state+'</span>';

    document.getElementById("et").innerHTML=d.et+" C";
    document.getElementById("bt").innerHTML=d.bt+" C";
    document.getElementById("target").innerHTML=d.target+" C";
    document.getElementById("mode").innerHTML =
    (d.mode=="MANUAL")
        ? "<span style='color:#16a34a;font-weight:bold'>MANUAL</span>"
        : "<span style='color:#dc2626;font-weight:bold'>AUTO</span>";

    if(d.mode=="MANUAL")
    {
        document.getElementById("btnManual").style.background="#16a34a";
        document.getElementById("btnManual").style.color="white";

        document.getElementById("btnAuto").style.background="#e5e7eb";
        document.getElementById("btnAuto").style.color="black";
    }
    else
    {
        document.getElementById("btnAuto").style.background="#dc2626";
        document.getElementById("btnAuto").style.color="white";

        document.getElementById("btnManual").style.background="#e5e7eb";
        document.getElementById("btnManual").style.color="black";
    }

    document.getElementById("req").innerHTML=
      (d.req=="ON"?"🔴 ON":"⚪ OFF");
    document.getElementById("req").className=
      "value "+(d.req=="ON"?"on":"off");

    document.getElementById("out").innerHTML=
      (d.out=="ON"?"🔴 ON":"⚪ OFF");
    document.getElementById("out").className=
      "value "+(d.out=="ON"?"on":"off");

    document.getElementById("power").innerHTML = d.power + " %";
    document.getElementById("pterm").innerHTML = d.pterm.toFixed(1);
    document.getElementById("iterm").innerHTML = d.iterm.toFixed(1);
    document.getElementById("dbg").innerHTML = d.dbg;
    document.getElementById("rssi").innerHTML=d.rssi+" dBm";
    document.getElementById("ssid").innerHTML=d.ssid;
    document.getElementById("link").innerHTML=d.link+" (MB ghi: "+d.mbWrites+")";

    let sec=d.uptime;
    let hh=Math.floor(sec/3600);
    sec%=3600;
    let mm=Math.floor(sec/60);
    sec%=60;

    document.getElementById("uptime").innerHTML=
      String(hh).padStart(2,'0')+":"+
      String(mm).padStart(2,'0')+":"+
      String(sec).padStart(2,'0');

    document.getElementById("fanpct").innerHTML=d.fan+" %";

    let f=document.getElementById("fanfill");

    f.style.width=d.fan+"%";

    if(d.fan<60)
      f.style.background="#22c55e";
    else if(d.fan<80)
      f.style.background="#f59e0b";
    else
      f.style.background="#ef4444";

  }

  catch(err){

    console.log(err);

    document.getElementById("conn").innerHTML="🔴 Disconnected";
    document.getElementById("conn").style.color="#dc2626";

  }

}

document.getElementById("btnManual").onclick = async function()
{
    await fetch("/mode?value=MANUAL");
};

document.getElementById("btnAuto").onclick = async function()
{
    await fetch("/mode?value=AUTO");
};

document.getElementById("btnWifi").onclick = async function()
{
    if(!confirm("Mở WiFi cài đặt ESP32-WIFI trong 3 phút?")) return;
    let r = await fetch("/wifisetup");
    alert(await r.text());
};

setInterval(upd,500);
upd();

</script></body></html>)rawliteral";
 server.send(200,"text/html",h);
}


//==================================================

double readTemp(Adafruit_MAX31856 &sensor)
{
  double t = sensor.readThermocoupleTemperature();

  if (isnan(t))
    return 0;

  return t;
}

//==================================================



//==================================================


void setState(RoastState s)
{
  if(roastState!=s)
  {
    roastState=s;
  }
}

//==================================================

void checkFaults()
{
  uint8_t f;

  etFault = false;
  f = ET.readFault();
  if(f)
  {
    etFault = true;
    heaterFaultLatch = true;
  }

  btFault = false;
  f = BT.readFault();
  if(f)
  {
    btFault = true;
    heaterFaultLatch = true;
  }
}

//==================================================

void readMAX31856()
{
  if (millis() - lastRead < 500)
    return;

  lastRead = millis();

  double bt = readTemp(BT);
  double et = readTemp(ET);

  checkFaults();   // G3

  // G2: chi cap nhat khi ca 2 gia tri hop le (readTemp tra 0 neu NaN)
  if (bt > 1.0 && bt < 400.0 && et > 1.0 && et < 400.0)
  {
    temp.bt = bt + BT_OFFSET;
    temp.et = et + ET_OFFSET;
    lastSensorUpdate = millis();
  }
}

void updateSensors()
{
    readMAX31856();
}

//==================================================

void processSerial()
{
  // Reserved for future debug commands
}

//==================================================

void applyHeaterOutput()
{
    //=========================================
  // Heater Time Window
  //=========================================

  if (millis() - heater.windowStart >= heater.windowSize)
  {
    heater.windowStart = millis();
  }
  
  //=========================================
  // Heater ON time (ms)
  //=========================================
  unsigned long onTime =
      (heater.windowSize * heater.power) / 100;

  if ((millis() - heater.windowStart) < onTime)
      heater.output = true;
  else
      heater.output = false;

  digitalWrite(LED_PIN, heater.output);
  digitalWrite(SSR_PIN, heater.output);
}

//==================================================
void Command_READ(Print &out)
{
  artisanReadCount++;

  // TC4 mapping:
  // field 1 = I Term
  // field 2 = ET
  // field 3 = BT
  // field 4 = Heater Power
  // field 5 = P Term
  // field 6 = PID Error
  // field 7 = Fan
  // field 8 = PID SV
  //
  // W2: ghép thành 1 chuỗi rồi gửi 1 lần (TCP gửi 1 gói thay vì 16 gói nhỏ).
  //     Định dạng giữ y hệt bản USB cũ.

  String r = "";
  r += String(pid.iTerm, 1);               r += ",";   // field 1: I Term
  r += String(temp.et, 1);                 r += ",";   // field 2: ET
  r += String(temp.bt, 1);                 r += ",";   // field 3: BT
  r += String(heater.power);               r += ",";   // field 4: Heater Power
  r += String(pid.pTerm, 1);               r += ",";   // field 5: P Term
  r += String(heater.target - temp.et, 1); r += ",";   // field 6: PID Error
  r += String(fan.level);                  r += ",";   // field 7: Fan
  r += String(heater.target);              r += "\r\n"; // field 8: PID SV

  out.print(r);
}
//==================================================


void stateControl()
{
  if(roastState==READY && heater.target>0)
  {
    setState(PREHEAT);
  }
}

void updatePID()
{
    //------------------------------------------
    // Calculate Error
    //------------------------------------------

    pid.error = heater.target - temp.et;

    //------------------------------------------
    // Derivative (reserved for future PID)
    //------------------------------------------

    pid.derivative =
        (pid.error - pid.lastError) / pid.dt;

    //------------------------------------------
    // Proportional Term
    //------------------------------------------

    pid.pTerm =
        pid.kp * pid.error;

    //------------------------------------------
    // Predict Integral
    //------------------------------------------

    float newIntegral =
        pid.integral +
        pid.error * pid.dt;

    //------------------------------------------
    // Integral Limit
    //------------------------------------------

    if (newIntegral > pid.integralLimit)
        newIntegral = pid.integralLimit;

    if (newIntegral < 0.0f)
        newIntegral = 0.0f;

    //------------------------------------------
    // Predict I Term
    //------------------------------------------

    float newITerm =
        pid.ki * newIntegral;

    //------------------------------------------
    // Predict Output
    //------------------------------------------

    float newOutput =
        pid.pTerm +
        newITerm;

    //------------------------------------------
    // Conditional Anti-Windup
    //------------------------------------------

    pid.integral = newIntegral;

    //------------------------------------------
    // Final I Term
    //------------------------------------------

    pid.iTerm =
        pid.ki * pid.integral;

    //------------------------------------------
    // PI Output
    //------------------------------------------

    pid.output =
        pid.pTerm +
        pid.iTerm;

    //------------------------------------------
    // Output Limit
    //------------------------------------------

    if (pid.output > 100.0f)
        pid.output = 100.0f;

    if (pid.output < 0.0f)
        pid.output = 0.0f;

    //------------------------------------------
    // Save Error
    //------------------------------------------

    pid.lastError = pid.error;
}

void heaterSafetyOff()
{
    heater.request = false;
    heater.power = 0;
    heater.output = false;

    pid.integral = 0;
    pid.iTerm = 0;
    pid.output = 0;
    pid.lastError = 0;
}

void heaterControl()
{
    if(roastState==IDLE || roastState==COOLING)
    {
        heaterSafetyOff();
        return;
    }
    else if (millis() - lastSensorUpdate > 2000)
    {
        heaterSafetyOff();
        return;
    }    
    else if(etFault || btFault || heaterFaultLatch)
    {
        heaterSafetyOff();
        return;
    }
    else if(heater.mode == HEATER_AUTO && heater.target <= 0)
    {
        heaterSafetyOff();
        return;
    }    
        else if(temp.et > MAX_ET_SAFE)
    {
        heaterFaultLatch = true;   // qua nhiet -> khoa, can RESET
        heaterSafetyOff();
        return;
    }
    else if(temp.et <= 0 || heater.target > MAX_ET_SAFE)
    {
        heaterSafetyOff();
        return;
    }
    else if(temp.bt > MAX_BT_SAFE)
    {
        heaterFaultLatch = true;   // BT quá nhiệt -> khóa, cần RESET
        heaterSafetyOff();
        return;
    }
    else if(fan.level < FAN_MIN_FOR_HEAT)
    {
        heaterSafetyOff();         // S4: quạt quá thấp -> cấm heater
        return;
    }
    else if(millis() - lastArtisanCmd > ARTISAN_TIMEOUT_MS)
    {
        heaterSafetyOff();         // S3: mất kết nối Artisan
        return;
    }
    if (heater.mode == HEATER_MANUAL)
    {
        heater.power = heater.manualPower;
        heater.power = constrain(heater.power,0,100);
        heater.request = (heater.power > 0);

        return;
    }
    else
    {
        unsigned long now = millis();

        if (now - pid.lastUpdate < pid.period)
            return;

        pid.dt = (now - pid.lastUpdate) / 1000.0f;

        pid.lastUpdate = now;

        updatePID();

        heater.power = (uint8_t)pid.output;
        heater.power = constrain(heater.power,0,100);
        heater.request = (heater.power > 0);
    }
}

//==================================================

void fanControl()
{
  fan.level = constrain(fan.level,1,100);

  int pwmValue = map(fan.level,1,100,0,255);

  ledcWrite(FAN_PIN,pwmValue);
}

//==================================================

//------------------------------------------
// W2: xử lý 1 lệnh Artisan (nội dung giữ nguyên bản cũ),
//     trả lời về đúng kênh đã gửi lệnh (out)
//------------------------------------------
void handleArtisanCommand(String msg, Print &out)
{
  lastArtisanCmd = millis();   // S3

  //---------------- READ

  if(msg=="READ")
  {
    Command_READ(out);
  }

  //---------------- CHAN

  else if(msg.startsWith("CHAN"))
  {
    return;
  }

  //---------------- UNITS

  else if(msg.startsWith("UNITS"))
  {
    return;
  }

  //---------------- ROAST EVENTS

  else if(msg=="ON")
  {
    setState(READY);
  }
  else if(msg=="OFF")
  {
    setState(IDLE);
    heater.target=0;
    heater.power = 0;
  }
  else if(msg=="CHARGE")
  {
    setState(ROAST);
  }
  else if(msg=="DROP")
  {
    setState(COOLING);
    heater.target=0;
    heater.power = 0;
  }
  else if(msg=="COOL END")
  {
    setState(READY);
  }
  else if(msg=="RESET")
  {
    setState(READY);

    heater.target = 0;
    heater.request = false;
    heater.output = false;
    heater.power = 0;
    
    heaterFaultLatch = false;

    fan.level = 1;
  }

  //---------------- HEAT

  else if(msg.startsWith("HEAT;"))
  {
      String value = msg.substring(5);

      //----------------------------------
      // MANUAL MODE
      //----------------------------------

      if (heater.mode == HEATER_MANUAL)
      {
          heater.manualPower = value.toInt();

          heater.manualPower = constrain(heater.manualPower, 0, 100);
      }

      //----------------------------------
      // AUTO MODE
      //----------------------------------

      else
      {
        heater.pendingTarget = value.toInt();

        if (heater.pendingTarget < 0)
            heater.pendingTarget = 0;

        heater.targetPending = true;
        heater.targetUpdateTime = millis();        
      }
  }

  //---------------- FAN

  else if(msg.startsWith("FAN;"))
  {
    String value=msg.substring(4);

    fan.level=value.toInt();
  }
}



//------------------------------------------
// W2: đọc lệnh từ USB và TCP
//     - USB: giữ nguyên cách đọc cũ
//     - TCP: đọc từng ký tự, không chặn loop
//     - Có lệnh USB trong 5 s gần nhất -> bỏ qua lệnh TCP (ưu tiên USB)
//------------------------------------------
void processArtisan()
{
  //---------------- USB

  if (Serial.available() > 0)
  {
    String msg = Serial.readStringUntil('\n');
    msg.trim();

    if (msg.length() > 0)
    {
      lastUsbCmd = millis();          // W1b
      handleArtisanCommand(msg, Serial);
    }
  }

  //---------------- TCP (WiFi)

  if (tcpClient.connected())
  {
    while (tcpClient.available() > 0)
    {
      char c = tcpClient.read();

      if (c == '\n')
      {
        String msg = tcpBuf;
        tcpBuf = "";
        msg.trim();

        if (msg.length() > 0)
        {
          lastTcpCmd = millis();

          bool usbActive = (millis() - lastUsbCmd < USB_PRIORITY_MS);
          if (!usbActive)
            handleArtisanCommand(msg, tcpClient);
        }
        break;                          // mỗi vòng loop xử lý 1 lệnh
      }
      else if (c != '\r')
      {
        tcpBuf += c;
        if (tcpBuf.length() > 64)       // chống dữ liệu rác
          tcpBuf = "";
      }
    }
  }
}

//==================================================
// Task prototypes
//==================================================
void taskNetwork();
void taskSensors();
void taskCommunication();
void taskRoaster();
void taskOutputs();

//==================================================
// Tasks
//==================================================

//------------------------------------------
void taskNetwork()
{
    //------------------------------------------
    // W4: trang cài đặt WiFi
    //------------------------------------------
    bool roastingNow = (roastState == PREHEAT || roastState == ROAST);

    // Bấm "Đổi WiFi" trên Dashboard -> tắt Dashboard, mở ESP32-WIFI
    if (portalRequest && !roastingNow)
    {
        portalRequest = false;
        delay(300);                         // để trình duyệt nhận câu trả lời
        server.stop();
        webStarted = false;
        wm.startConfigPortal(SETUP_AP_NAME);   // không mật khẩu
    }

    if (wm.getConfigPortalActive())
    {
        if (wm.process())                   // đã lưu và vào được WiFi mới
            restartPending = true;
        server.handleClient();              // (Dashboard đang tắt, không ảnh hưởng)
        updateModbusRegs();
        mb.task();
        return;                             // không tự kết nối lại khi đang cài đặt
    }

    // Trang cài đặt đã đóng (hết 3 phút hoặc đã lưu) -> bật lại Dashboard
    if (!webStarted)
    {
        server.begin();
        webStarted = true;
    }

    // Đã đổi WiFi -> khởi động lại để áp dụng (không khởi động lại khi đang rang)
    if (restartPending && !roastingNow)
    {
        delay(500);
        ESP.restart();
    }

    //------------------------------------------
    // W1b/W2: kết nối lại WiFi
    //  - Đang rang qua USB      -> không thử (ưu tiên mẻ rang)
    //  - Đang rang qua WiFi     -> thử lại mỗi 5 s
    //  - Còn lại                -> thử lại mỗi 30 s
    //------------------------------------------
    bool usbActive = (millis() - lastUsbCmd < USB_PRIORITY_MS);
    bool roasting  = (roastState == PREHEAT || roastState == ROAST);
    unsigned long retry = roasting ? 5000UL : 30000UL;

    if (millis() - lastWifiCheck > retry)
    {
        lastWifiCheck = millis();
        if (WiFi.status() != WL_CONNECTED && !(usbActive && roasting))
            WiFi.reconnect();
    }

    //------------------------------------------
    // W2: nhận kết nối TCP từ Artisan
    //  Kết nối mới thay thế kết nối cũ (tránh kẹt khi kết nối cũ
    //  đã chết mà ESP32 chưa biết, ví dụ sau khi rớt WiFi)
    //------------------------------------------
    if (tcpServer.hasClient())
    {
        if (tcpClient) tcpClient.stop();
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        tcpClient = tcpServer.accept();
#else
        tcpClient = tcpServer.available();
#endif
        tcpClient.setNoDelay(true);   // gửi ngay, không gom gói
        tcpBuf = "";
        tcpConnects++;
    }

    if (tcpClient && !tcpClient.connected())
        tcpClient.stop();

    //------------------------------------------
    // W3: Modbus TCP
    //------------------------------------------
    updateModbusRegs();
    mb.task();

    server.handleClient();
}

//------------------------------------------
void taskSensors()
{
    updateSensors();
}

//------------------------------------------
void taskCommunication()
{
    processArtisan();

    //------------------------------------------
    // Apply Pending Heater Target
    //------------------------------------------
    if (heater.targetPending)
    {
        if (millis() - heater.targetUpdateTime >= 200)
        {
            heater.target = heater.pendingTarget;
            heater.targetPending = false;

            if (roastState == READY && heater.target > 0)
                setState(PREHEAT);
        }
    }    
}

//------------------------------------------
void taskRoaster()
{
    stateControl();
    heaterControl();
    fanControl();
}

//------------------------------------------
void taskOutputs()
{
    applyHeaterOutput();
}



//==================================================

void setup()
{
  // S1: SSR/LED ve LOW ngay dau tien (truoc khi cho WiFi)
  pinMode(SSR_PIN, OUTPUT);
  digitalWrite(SSR_PIN, LOW);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(115200);
  Serial.setTimeout(50);

  //------------------------------------------
  // W4: kết nối WiFi bằng thông tin đã lưu trong ESP32.
  //     Không vào được -> mở WiFi "ESP32-WIFI" (không chặn: USB vẫn rang được)
  //------------------------------------------
  WiFi.mode(WIFI_STA);
  loadNetConfig();

  wm.setDebugOutput(false);                 // BẮT BUỘC: không in ra Serial (giao thức Artisan USB)
  wm.setSTAStaticIPConfig(netIP, netGW, netSN, netDNS);
  wm.setSaveConfigCallback(saveNetConfig);   // lưu IP sau khi vào WiFi mới thành công
  wm.setConfigPortalBlocking(false);        // không chặn (nguyên tắc W1)
  wm.setConfigPortalTimeout(PORTAL_TIMEOUT_S);
  wm.setConnectTimeout(WIFI_CONNECT_S);
  wm.setWiFiAutoReconnect(false);           // W1b: firmware tự kết nối lại
  wm.setTitle("dst Fluid Bed Roaster");

  bool wifiOK = wm.autoConnect(SETUP_AP_NAME);   // không mật khẩu

  WiFi.setAutoReconnect(false);  // W1b
  WiFi.setSleep(false);          // W1: tắt tiết kiệm điện WiFi, giảm trễ

  server.on("/",handleRoot);
  server.on("/json", handleJson);
  server.on("/mode", handleMode);
  server.on("/wifisetup", handleWifiSetup);   // W4

  // W4: trang cài đặt WiFi đang dùng cổng 80 -> chỉ bật Dashboard khi không mở cài đặt
  if (wifiOK || !wm.getConfigPortalActive())
  {
    server.begin();
    webStarted = true;
  }
  tcpServer.begin();             // W2: Artisan qua WiFi, cổng 8888
  tcpServer.setNoDelay(true);

  // W3: Modbus TCP, cổng 502
  mb.server();
  mb.addHreg(MB_ET, 0, MB_READ_N);
  mb.addHreg(MB_W_HEAT, 0, MB_WRITE_N);
  mb.onGetHreg(MB_ET, cbModbusRead, MB_READ_N);
  mb.onSetHreg(MB_W_HEAT, cbModbusWrite, MB_WRITE_N);
  //Serial.println("Web server started");

  // LED onboard

  pinMode(LED_PIN,OUTPUT);
  digitalWrite(LED_PIN,LOW);

  // SSR

  pinMode(SSR_PIN,OUTPUT);
  digitalWrite(SSR_PIN,LOW);

  heater.request=false;

  // HP Fan

  pinMode(FAN_PIN,OUTPUT);
  ledcAttach(FAN_PIN,100,8);

  // MAX31856

  delay(1000);

  BT.begin();
  ET.begin();

  BT.setThermocoupleType(MAX31856_TCTYPE_K);
  ET.setThermocoupleType(MAX31856_TCTYPE_K);

  BT.setNoiseFilter(MAX31856_NOISE_FILTER_50HZ);
  ET.setNoiseFilter(MAX31856_NOISE_FILTER_50HZ);

  BT.setConversionMode(MAX31856_CONTINUOUS);
  ET.setConversionMode(MAX31856_CONTINUOUS);

  heater.mode = HEATER_AUTO;
  heater.manualPower = 30;
  
  pid.kp = 5.0f;
  pid.ki = 0.15f;
  pid.kd = 0.0f;

  pid.lastUpdate = millis();
  pid.period = 200;

  enableLoopWDT();   // S7: loop() treo > ~5 s -> ESP32 tự reset -> S1 kéo SSR về LOW
}

//==================================================

void loop()

{

    taskNetwork();

    taskSensors();

    taskCommunication();

    taskRoaster();

    taskOutputs();
}

