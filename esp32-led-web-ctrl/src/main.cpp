#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <WebServer.h>
#include<Adafruit_AHTX0.h>

#define LED_PIN 5
#define NUM_LEDS 12

Adafruit_AHTX0 aht;

const char* id = "your id";
const char* password = "your password";

Adafruit_NeoPixel deng(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
WebServer Server(80);



const char html_page[] = R"rawliteral(
<!--html--> 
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
  </style>
</head>
<body>
  <button onclick="control('blue')">blue</button>
  <button onclick="control('green')">green</button>
  <button onclick="control('red')">red</button>
  <button onclick="control('off')">off</button>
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
<!--!html--> 
)rawliteral";

void setup() {
  Serial.begin(115200);
  
  deng.begin();
  deng.setBrightness(20); 
  deng.show();

  WiFi.mode(WIFI_STA);
  WiFi.begin(id, password);
  
  Serial.print("正在连接Wi-Fi");
  
  // 这里把 5000 改成了 500，方便你快速看到打印点
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500); 
  }

  Serial.println("\n连接成功");
  Serial.print("IP地址: ");
  Serial.println(WiFi.localIP());

  aht.begin();

  Server.on("/", []() {
    
    sensors_event_t h,temp;
    aht.getEvent(&h,&temp);
/*
    if(temp.temperature>=27){
      deng.fill(deng.Color(255,0,0));
      deng.show();
    }
    else {
      deng.fill(deng.Color(0,255,0));
      deng.show();
    }
     计划加入的温度识别功能*/
    Server.send(200, "text/html", html_page);
  });

  Server.on("/light/ctrl", HTTP_POST, []() {
    String action = Server.arg("plain");

    if (action == "blue") {
      deng.fill(deng.Color(0, 0, 255)); // 蓝灯
      deng.show();
    }
    else if (action == "green") {
      deng.fill(deng.Color(0, 255, 0)); // 灯
      deng.show();
    }
    else if (action == "red") {
      deng.fill(deng.Color(255, 0, 0)); // 灯
      deng.show();
    }
    else if (action == "off") {
      deng.fill(deng.Color(0, 0, 0));
      deng.show();
    }
    
    Server.send(200, "text/plain", "ok");
  });
  
  Server.begin();
}

void loop() {
  // 注意：loop里最好不要放 delay
  // 因为 delay 会卡住 handleClient，导致网页点按有延迟。
  Server.handleClient(); 
}
