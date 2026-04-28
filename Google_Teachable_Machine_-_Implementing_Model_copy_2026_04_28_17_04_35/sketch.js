/* 
  Google Teachable Machine
  Implementing model
*/

let video;
let label = "Ukendt"; // To store the predicted class
let confidence = 0; // To store the prediction confidence percentage

let farve = label

// ===== MQTT SETUP =====

// Load MQTT.js
const mqttUrl = "https://unpkg.com/mqtt/dist/mqtt.min.js";
const script = document.createElement("script");
script.src = mqttUrl;
document.head.appendChild(script);

let mqttClient;
let topic = "esp32IDS/idsworld"; // Same topic as your ESP32

script.onload = function () {
  setupMQTT();
};

function setupMQTT() {
  let randomId = "p5js_" + Math.random().toString(36).substr(2, 5);
  let broker = "wss://public.cloud.shiftr.io:443";

  mqttClient = mqtt.connect(broker, {
    clientId: randomId,
    username: "public",
    password: "public",
  });

  mqttClient.on("connect", () => {
    console.log("MQTT Connected");
  });

  mqttClient.on("error", (err) => {
    console.log("MQTT Error:", err);
  });
}

// The classifier
let classifier;

// Copy and paste your model URL here
let modelURL = "https://teachablemachine.withgoogle.com/models/4lCBXFyIf/";

// Load the model
function preload() {
  classifier = ml5.imageClassifier(modelURL + "model.json");
}

function setup() {
  createCanvas(640, 520);
  
  // Create the video
  video = createCapture(VIDEO);
  video.hide();

  // Call the classifying function (inference)
  classifyVideo();
}

// Function to classify the image in the video
function classifyVideo() {
  classifier.classify(video, gotResults);
}

function draw() {
  background(0);
  
  // Flip the webcam video
  translate(video.width, 0);
  scale(-1, 1);
  
  // Draw the video
  image(video, 0, 0);
  
  // Return to normal
  resetMatrix();

  // Draw the label
  textSize(32);
  textAlign(CENTER, CENTER);
  fill(255);
  text(label + "("+confidence+"%)", width / 2, height - 16);
  
  
  if(label=="Fokuseret 2"){
    
     fill("green") ;
     circle(100, 500, 25,);
  }else if(label=="") {
    fill("red")
    circle(100, 500, 25,);
  }
    else if(label=="Fokuseret 1"){
    
     fill("green") ;
     circle(100, 500, 25,);
  }else{
    fill("red")
    circle(100, 500, 25,);
  }
  

  
  
  

  
  
  
}

// Get the classification
function gotResults(error, results) {
  if (error) {
    console.error(error);
    return;
  }

  if (results[0].confidence > 0.9) {
    label = results[0].label;
    confidence = (results[0].confidence * 100).toFixed(2);
    
    sendMQTTMessage(label, confidence);

  }

  classifyVideo();
}


function sendMQTTMessage(label, confidence) {
  if (mqttClient && mqttClient.connected) {
    const payload = JSON.stringify({ label, confidence});
    mqttClient.publish(topic, payload);
    console.log("MQTT.js message sent:", payload);
  } else {
    console.warn("MQTT.js client not connected");
  }
}