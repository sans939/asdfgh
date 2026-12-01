#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_AHTX0.h>

#define LED_PIN 5
#define NUM_LEDS 12

Adafruit_AHTX0 aht;

const char *id = "your id";
const char *password = "your password";

Adafruit_NeoPixel deng(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
WebServer Server(80);



unsigned long lastTime = 0; // unsigned 表示无符号的整数类型，可以给正数分配更大范围
unsigned long lasteffectTime = 0;// 用于特效刷新，与下面的秒表搭配

int animstep = 0; // 用于记录动画的步骤(帧)

String color_now = "off"; // 用于记录当前的灯光颜色状态
String effect_now = "off"; // 用于记录当前的灯光效果状态


const char html_page[] = R"rawliteral(
<!-html-> 
<!DOCTYPE html>
<html>
<head><meta charset="utf-8">
  <style>
    /* 这里就是 CSS 规则 */
    button {
      width: 80%;             /* 宽度占屏幕宽度的 80% */
      height: 60px;           /* 高度设为 60 像素 */
      font-size: 24px;        /* 字体放大到 24 像素 */
      margin: 20px 10%;       /* 上下留 20 像素，左右各留 10% (居中) */
      background-color: #4CAF50; /* 绿色背景 */
      color: white;           /* 白色字体 */
      border: none;           /* 去掉难看的边框 */
      border-radius: 10px;    /* 圆角，更好看 */
    }
    /* 针对 <a> 标签的规则 */
    a {
      display: block;              /* 关键：把行内元素变成块级元素，这样才能设宽高 */
      width: 80%;                  /* 宽度占 80% */
      height: 60px;                /* 高度 60 像素 */
      line-height: 60px;           /* 关键：让文字垂直居中（行高等于高度） */
      text-align: center;          /* 文字水平居中 */
      font-size: 24px;             /* 字体放大 */
      margin: 20px 10%;            /* 外边距，左右各留 10% 实现居中 */
      
      background-color: #4CAF50;   /* 绿色背景 */
      color: white;                /* 白色字体 */
      text-decoration: none;       /* 关键：去掉 <a> 标签默认的下划线 */
      border-radius: 10px;         /* 圆角 */
    }
    
    /* 可选：鼠标按下去或者悬停时变暗一点，增加真实感 */
    a:active {
      background-color: #3e8e41;
    }
  </style>
</head>
<title>ESP32 LED Control</title>
<body>
  <a href="/light/ctrl/blue">Blue</a>
  <a href="/light/ctrl/green">Green</a>
  <a href="/light/ctrl/red">Red</a>
  <button onclick="control('off')">off</button>
  <button onclick="control('auto')">auto</button>
    <script>
      function control(state){
        fetch('/light/ctrl',{
          method : 'POST',
          body : state 
        })
        .then(response => console.log("指令发送成功")) 
        .catch(err => console.error(err));
      }
    </script>
</body>
</html>
<!-!html-> 
)rawliteral";

const char html_blue_page[]= R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>Blue Light</title>
</head>
<body>
  <h1>Blue Light</h1>
  <button onclick="playEffect('zhuang')">对撞</button>
  <button onclick="playEffect('tuowei')">拖尾</button>
  <button onclick="playEffect('off')">关闭</button>
  <script>
    function playEffect(effect) {
      fetch('/light/effect',{
        method: 'POST',
        body: effect
      })
      .then(response => console.log("指令发送成功"))
      .catch(err => console.error(err));
    }
  </script>
</body>
</html>
)rawliteral";
const char html_red_page[]= R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>Red Light</title>
</head>
<body>
  <h1>Red Light</h1>
  <button onclick="playEffect('zhuang')">对撞</button>
  <button onclick="playEffect('tuowei')">拖尾</button>
  <button onclick="playEffect('off')">关闭</button>
  <script>
    function playEffect(effect) {
      fetch('/light/effect',{
        method: 'POST',
        body: effect
      })
      .then(response => console.log("指令发送成功"))
      .catch(err => console.error(err));
    }
  </script>
</body>
</html>
)rawliteral";
const char html_green_page[]= R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>Green Light</title>
</head>
<body>
  <h1>Green Light</h1>
  <button onclick="playEffect('zhuang')">对撞</button>
  <button onclick="playEffect('tuowei')">拖尾</button>
  <button onclick="playEffect('off')">关闭</button>
  <script>
    function playEffect(effect) {
      fetch('/light/effect',{
        method: 'POST',
        body: effect
      })
      .then(response => console.log("指令发送成功"))
      .catch(err => console.error(err));
    }
  </script>
</body>
</html>
)rawliteral";
bool autoMode = false; // 用于控制自动模式的标志
void playtuoowei(String color);
void playduizhuang(String color);
void setup()
{
  autoMode = true; // 初始化为自动模式
  Serial.begin(115200);

  deng.begin();
  deng.setBrightness(20);
  deng.show();

  WiFi.mode(WIFI_STA);
  WiFi.begin(id, password);

  Serial.print("正在连接Wi-Fi");

  // 这里把 5000 改成了 500，方便你快速看到打印点
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\n连接成功");
  Serial.print("IP地址: ");
  Serial.println(WiFi.localIP());

  aht.begin();

  Server.on("/", []()
            { Server.send(200, "text/html", html_page); });

  Server.on("/light/ctrl", HTTP_POST, []()
            {
    String action = Server.arg("plain");
    if (action == "off") {
      deng.fill(deng.Color(0, 0, 0));
      deng.show();
      autoMode = false; // 关闭自动模式
    }
    else if (action == "auto") {
      autoMode = true;
    }
    Server.send(200, "text/plain", "ok"); });


  Server.on("/light/ctrl/blue", HTTP_GET,[](){
    autoMode = false; // 关闭自动模式
    color_now = "blue"; // 更新当前颜色状态为蓝色
    Server.send(200,"text/html",html_blue_page);
  });
    Server.on("/light/ctrl/green", HTTP_GET,[](){
    autoMode = false; // 关闭自动模式
    color_now = "green"; // 更新当前颜色状态为绿色
    Server.send(200,"text/html",html_green_page);
  });
    Server.on("/light/ctrl/red", HTTP_GET,[](){
    autoMode = false; // 关闭自动模式
    color_now = "red"; // 更新当前颜色状态为红色
    Server.send(200,"text/html",html_red_page);
  });
  Server.on("/light/effect",HTTP_POST,[](){
    String effect = Server.arg("plain");
    if (effect == "zhuang") {effect_now = "zhuang";animstep=0;} // 更新当前效果状态为对撞
    else if (effect == "tuowei") {effect_now = "tuowei";animstep=0 ;} // 更新当前效果状态为拖尾
    else if (effect == "off") {
      animstep=0;
      deng.fill(deng.Color(0, 0, 0));
      deng.show();
      effect_now = "off"; // 更新当前效果状态为关闭
    }
    Server.send(200, "text/plain", "ok");
  });


  Server.begin();
}
void loop()
{
  // 注意：loop里最好不要放 delay
  // 因为 delay 会卡住 handleClient，导致网页点按有延迟。
  Server.handleClient();
  if (millis() - lastTime > 1000)
  { // 每秒检查一次温度
    lastTime = millis();
    // millis() 是一个返回自程序开始运行以来的毫秒数的函数，适合用来做定时器,esp32自带，没有刷新代码
    if (autoMode)
    {

      sensors_event_t h, temp;
      aht.getEvent(&h, &temp);
      if (temp.temperature < 20)
      {
        deng.fill(deng.Color(0, 0, 255)); // 蓝灯
        deng.show();
      }
      else if (temp.temperature >= 20 && temp.temperature < 30)
      {
        deng.fill(deng.Color(0, 255, 0)); // 绿灯
        deng.show();
      }
      else if (temp.temperature >= 30)
      {
        deng.fill(deng.Color(255, 0, 0)); // 红灯
        deng.show();
      }
    }
  }
  if(!autoMode&&millis()-lasteffectTime>100){//刷新特效
    lasteffectTime=millis();
    if(effect_now=="tuowei"){
      playtuoowei(color_now);
    }
    else if(effect_now=="zhuang"){
      playduizhuang(color_now);
    }
  }
}
void playtuoowei(String color){
  if (animstep < 0 || animstep >= NUM_LEDS) animstep = 0; // 帧号越界就回到起点
  deng.clear();
  int g=0,r=0,b=0;
  if(color=="blue"){b=255;}
  else if(color=="green"){g=255;}
  else if(color=="red"){r=255;}
  deng.setPixelColor(animstep, deng.Color(r, g, b));  // 头部保持全亮
  int bright = 200;
  for (int k = 1; k <= 5; k++) {                      // 尾巴只取后面 5 颗，从 k=1 开始
    int i1 = (animstep - k + NUM_LEDS) % NUM_LEDS;
    deng.setPixelColor(i1, deng.Color(r*bright/255, g*bright/255, b*bright/255));
    if (bright >= 50) { bright -= 50; }
  }
  deng.show();
  animstep = (animstep + 1) % NUM_LEDS;             // 帧号自增，循环
}
void playduizhuang(String color){
  deng.clear();
  int g=0,r=0,b=0;
  int led1=animstep,led2=11-animstep;
  if(color=="blue"){b=255;}
  else if(color=="green"){g=255;}
  else if(color=="red"){r=255;}
  if(animstep<6){
    deng.setPixelColor(led1,deng.Color(r,g,b));
    deng.setPixelColor(led2,deng.Color(r,g,b));
    animstep++;
  }
  else if(animstep>=6) animstep=0;
  deng.show();
}
