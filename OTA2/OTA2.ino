#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>

const char* ssid = "Hotspot_MeetingRoom";
const char* password = "Meeting@Tsu2025";


//variabel untuk Blink LED internal ESP32
const int LED_PIN = 2;
unsigned long previousMillis = 0;
const long interval = 1000;  // interval dalam ms
int ledState = LOW;

WebServer server(80);

/* Login Page */
String login_page = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Login</title>
    <style>
      body {
        background: #3498db;
        font-family: sans-serif;
        font-size: 14px;
        color: #777;
        display: flex;
        justify-content: center;
        align-items: center;
        height: 100vh;
        margin: 0;
      }
      form {
        background: #fff;
        width: 100%;
        max-width: 300px;
        padding: 30px 20px; /* Added left/right padding to card */
        border-radius: 5px;
        box-shadow: 0px 0px 15px rgba(0,0,0,0.2);
        text-align: center;
      }
      h1 {
        margin-bottom: 20px;
      }
      input {
        width: 100%;
        height: 44px;
        border-radius: 4px;
        margin: 10px 0;
        font-size: 15px;
        background: #f1f1f1;
        border: none;
        box-sizing: border-box; /* Ensures padding stays inside width */
        padding: 0 10px; /* Optional: internal spacing inside input text */
      }
      .btn {
        background: #3498db;
        color: #fff;
        border: none;
        cursor: pointer;
      }
    </style>
  </head>
  <body>
    <form name="loginForm" onsubmit="return check(this)">
      <h1>ESP32 Login</h1>
      <input name="userid" placeholder="User ID">
      <input name="pwd" placeholder="Password" type="password">
      <input type="submit" class="btn" value="Login">
    </form>
    <script>
      function check(form) {
        if (form.userid.value === 'aldy' && form.pwd.value === 'aldy') {
          window.location.href = '/serverIndex';
          return false;
        } else {
          alert('Error: Invalid Username or Password');
          return false;
        }
      }
    </script>
  </body>
  </html>

)rawliteral";

/* Main OTA Update Page */
String main_page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Update</title>
  <style>
    body {
      background: #3498db;
      font-family: sans-serif;
      font-size: 14px;
      color: #777;
      display: flex;
      justify-content: center;
      align-items: center;
      height: 100vh;
      margin: 0;
    }
    form {
      background: #fff;
      max-width: 300px;
      width: 100%;
      padding: 30px;
      border-radius: 5px;
      text-align: center;
      box-shadow: 0px 0px 15px rgba(0,0,0,0.2);
    }
    #file-input, input {
      width: 100%;
      height: 44px;
      border-radius: 4px;
      margin: 10px auto;
      font-size: 15px;
    }
    input {
      background: #f1f1f1;
      border: 0;
      padding: 0 15px;
    }
    #file-input {
      padding: 0;
      border: 1px solid #ddd;
      line-height: 44px;
      text-align: left;
      display: block;
      cursor: pointer;
    }
    #bar, #prgbar {
      background-color: #f1f1f1;
      border-radius: 10px;
    }
    #bar {
      background-color: #3498db;
      width: 0%;
      height: 10px;
    }
    .btn {
      background: #3498db;
      color: #fff;
      cursor: pointer;
    }
  </style>
</head>
<body>
  <form method="POST" action="#" enctype="multipart/form-data" id="upload_form">
    <input type="file" name="update" id="file" onchange="sub(this)" style="display:none">
    <label id="file-input" for="file">   Choose file...</label>
    <input type="submit" class="btn" value="Update">
    <br><br>
    <div id="prg"></div>
    <br>
    <div id="prgbar"><div id="bar"></div></div>
  </form>

  <script src="https://ajax.googleapis.com/ajax/libs/jquery/3.2.1/jquery.min.js"></script>
  <script>
    function sub(obj){
      var fileName = obj.value.split('\\\\');
      document.getElementById('file-input').innerHTML = '   ' + fileName[fileName.length - 1];
    }

    $('form').submit(function(e){
      e.preventDefault();
      var form = $('#upload_form')[0];
      var data = new FormData(form);

      $.ajax({
        url: '/update',
        type: 'POST',
        data: data,
        contentType: false,
        processData: false,
        xhr: function() {
          var xhr = new window.XMLHttpRequest();
          xhr.upload.addEventListener('progress', function(evt) {
            if (evt.lengthComputable) {
              var per = evt.loaded / evt.total;
              $('#prg').html('progress: ' + Math.round(per * 100) + '%');
              $('#bar').css('width', Math.round(per * 100) + '%');
            }
          }, false);
          return xhr;
        },
        success: function(d, s) {
          console.log('success!');
        },
        error: function (a, b, c) {
          console.log('error');
        }
      });
    });
  </script>
</body>
</html>
)rawliteral";


/* Setup function */
void setup(void) {
  Serial.begin(115200);
  pinMode(2, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // memulai DNS server , untuk memberi domain pada esp32
  if (!MDNS.begin("esp32")) {  // alamat web --->  http://esp32.local
    Serial.println("Error setting up MDNS responder!");
    while (1) {
      delay(1000);
    }
  }

  Serial.println("mDNS responder started");

  //handle login page
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/html", login_page);
  });


  //handle main page
  server.on("/serverIndex", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/html", main_page);
  });


  //handle untuk upload program
  server.on(
    "/update", HTTP_POST, []() {
      server.sendHeader("Connection", "close");
      server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
      ESP.restart();
    },
    []() {
      HTTPUpload& upload = server.upload();
      if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
          Update.printError(Serial);
        }
      } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
          Update.printError(Serial);
        }
      } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
          Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
        } else {
          Update.printError(Serial);
        }
      }
    });

  //memulai server
  server.begin();
  Serial.println("HTTP server started");
}

void loop(void) {
  server.handleClient();

  //loop untuk blink LED
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    ledState = not(ledState);
    digitalWrite(LED_PIN, ledState);
  }
}