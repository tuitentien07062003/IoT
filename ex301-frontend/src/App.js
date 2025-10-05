import React, { useState, useEffect } from "react";
import axios from "axios";
import {
  Button,
  Container,
  Typography,
  Box,
  FormControlLabel,
  Checkbox,
  Slider,
} from "@mui/material";
import MicIcon from "@mui/icons-material/Mic";
import "./App.css";

function App() {
  const [ledDevice, setLedDevice] = useState(null);
  const [isListening, setIsListening] = useState(false);
  const [blinkEnabled, setBlinkEnabled] = useState(false);
  const [currentColorHex, setCurrentColorHex] = useState("#ff0000");
  const [blinkSpeed, setBlinkSpeed] = useState(500);
  const [brightness, setBrightness] = useState(255);

  useEffect(() => {
    axios.get("http://localhost:8080/devices").then((res) => {
      const led = res.data.find((d) => d.topic === "/topic/color");
      setLedDevice(led);
    });
  }, []);

  const sendLedCommand = async (value) => {
    if (!ledDevice) return;
    await axios.post(
      `http://localhost:8080/devices/${ledDevice.id}/control`,
      value,
      { headers: { "Content-Type": "text/plain" } }
    );
  };

  // Chọn màu LED
  const handleColorSelect = (hex) => {
    setCurrentColorHex(hex);
    const r = parseInt(hex.slice(1, 3), 16);
    const g = parseInt(hex.slice(3, 5), 16);
    const b = parseInt(hex.slice(5, 7), 16);
    sendLedCommand(`${r},${g},${b}`);
  };

  // Độ sáng
  const handleBrightnessChange = (event, value) => {
    setBrightness(value);
    sendLedCommand(`BRIGHT:${value}`);
  };

  // Bật/tắt nháy
  const handleBlinkToggle = (event) => {
    const enabled = event.target.checked;
    setBlinkEnabled(enabled);
    sendLedCommand(enabled ? "3" : "4"); // 3 = bật nháy, 4 = tắt nháy
  };

  // Tắt LED hoàn toàn
  const handleTurnOff = () => {
    setBlinkEnabled(false);
    setCurrentColorHex("#000000");
    sendLedCommand("x"); // gửi lệnh tắt ESP32
  };

  // Thêm hàm xử lý giọng nói
  const startVoiceRecognition = () => {
    // Web Speech API
    const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
    if (!SpeechRecognition) {
      alert("Trình duyệt không hỗ trợ Voice Recognition");
      return;
    }

    const recognition = new SpeechRecognition();
    recognition.lang = "vi-VN"; // ngôn ngữ tiếng Việt
    recognition.continuous = false;

    recognition.onstart = () => {
      setIsListening(true);
    };

    recognition.onend = () => {
      setIsListening(false);
    };

    recognition.onresult = (event) => {
      const transcript = event.results[0][0].transcript.toLowerCase();
      console.log("Bạn nói:", transcript);

      if (transcript.includes("đỏ")) {
        handleColorSelect("#ff0000");
      } else if (transcript.includes("xanh lá")) {
        handleColorSelect("#00ff00");
      } else if (transcript.includes("xanh dương")) {
        handleColorSelect("#0000ff");
      } else if (transcript.includes("tắt")) {
        handleTurnOff();
      } else if (transcript.includes("nháy")) {
        setBlinkEnabled(true);
        sendLedCommand("3"); // bật nháy
      } else if (transcript.includes("dừng nháy")) {
        setBlinkEnabled(false);
        sendLedCommand("4"); // tắt nháy
      } else {
        alert("Không nhận diện được lệnh!");
      }
    };

    recognition.start();
  };


  return (
    <Container className="app-container">
      <Typography variant="h4" gutterBottom>
        💡 Điều khiển LED nhiều màu
      </Typography>

      {ledDevice ? (
        <>
        {/* Box điều chỉnh màu */}
          <Box sx={{ display: "flex", gap: 1, mt: 2, justifyContent: "center" }}>
              <div
                onClick={() => handleColorSelect("#ff0000")}
                style={{
                  width: 40,
                  height: 40,
                  backgroundColor: "#ff0000",
                  cursor: "pointer",
                  borderRadius: 6,
                  border: currentColorHex === "#ff0000" ? "2px solid black" : "1px solid #ccc",
                }}
              />
              <div
                onClick={() => handleColorSelect("#00ff00")}
                style={{
                  width: 40,
                  height: 40,
                  backgroundColor: "#00ff00",
                  cursor: "pointer",
                  borderRadius: 6,
                  border: currentColorHex === "#00ff00" ? "2px solid black" : "1px solid #ccc",
                }}
              />
              <div
                onClick={() => handleColorSelect("#0000ff")}
                style={{
                  width: 40,
                  height: 40,
                  backgroundColor: "#0000ff",
                  cursor: "pointer",
                  borderRadius: 6,
                  border: currentColorHex === "#0000ff" ? "2px solid black" : "1px solid #ccc",
                }}
              />
            <input
              type="color"
              value={currentColorHex}
              onChange={(e) => handleColorSelect(e.target.value)}
              style={{ width: 80, height: 40, border: "none", cursor: "pointer" }}
            />
            <Button
              variant="outlined"
              className="btn-off"
              onClick={handleTurnOff}
              style={{ marginLeft: 10 }}
            >
              TẮT
            </Button>
          </Box>

        {/* Box độ sáng */}
          <Box className="slider-container" sx={{ display: "flex", justifyContent: "center", mt: 2 }}>
            <Typography sx={{ mr: 2 }}>Độ sáng</Typography>
            <Slider
              value={brightness}
              onChange={handleBrightnessChange}
              min={0}
              max={255}
              step={1}
              valueLabelDisplay="auto"
              sx={{ width: 200 }}
            />
          </Box>
 
        {/* Box nháy */}
          <Box className="slider-container" sx={{ display: "flex", justifyContent: "center" }}>
            <FormControlLabel
            control={
              <Checkbox checked={blinkEnabled} onChange={handleBlinkToggle} />
            }
            label="Nháy"
          />
            {/* <Typography className="slider-label">Tốc độ nháy (ms)</Typography> */}
            <Slider
              value={blinkSpeed}
              onChange={(e, value) => {
                setBlinkSpeed(value);
                sendLedCommand(`SPEED:${value}`);
              }}
              min={50}
              max={2000}
              step={50}
              valueLabelDisplay="auto"
            />
          </Box>

        {/* Box nhận giọng nói */}
          <Box>
            <Button
              variant="contained"
              className={`btn-voice ${isListening ? "listening" : ""}`}
              startIcon={<MicIcon />}
              onClick={startVoiceRecognition}
            >
              {isListening ? "🎤 Đang nghe..." : "🎤 Điều khiển bằng giọng nói"}
            </Button>
          </Box>

        </>
      ) : (
        <Typography>⚠️ Chưa tìm thấy thiết bị LED</Typography>
      )}
    </Container>
  );
}

export default App;
