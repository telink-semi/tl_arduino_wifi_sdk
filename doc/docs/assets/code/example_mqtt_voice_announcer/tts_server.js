/********************************************************************************************************
 * @file    tts_server.js
 *
 * @par     Copyright (c) 2026, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
 *
 *          Licensed under the Apache License, Version 2.0 (the "License");
 *          you may not use this file except in compliance with the License.
 *          You may obtain a copy of the License at
 *
 *              http://www.apache.org/licenses/LICENSE-2.0
 *
 *          Unless required by applicable law or agreed to in writing, software
 *          distributed under the License is distributed on an "AS IS" BASIS,
 *          WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *          See the License for the specific language governing permissions and
 *          limitations under the License.
 *
 *******************************************************************************************************/

const express = require('express');
const multer = require('multer');
const cors = require('cors');
const path = require('path');
const fs = require('fs');
const { v4: uuidv4 } = require('uuid');
const AipSpeech = require('baidu-aip-sdk').speech;
const os = require('os');

const app = express();
const PORT = process.env.PORT || 3000;

const API_KEY = process.env.BAIDU_API_KEY;
const SECRET_KEY = process.env.BAIDU_SECRET_KEY;
const client = new AipSpeech('', API_KEY, SECRET_KEY);

if (!fs.existsSync('audio')) {
  fs.mkdirSync('audio');
}

function getLocalIp() {
  const interfaces = os.networkInterfaces();
  for (let name of Object.keys(interfaces)) {
      for (let iface of interfaces[name]) {
          if (iface.family === 'IPv4' && !iface.internal) {
              return iface.address;
          }
      }
  }
  
  return '127.0.0.1';
}


async function text2audio(text, fileName) {
    // The text content to be converted
    const defaultOptions = {
        tex: text,
        lan: 'zh',  // Note: here it's lan not lang
        ctp: 1,     // Client type
        spd: 5,     // Speech speed: 0-9
        pit: 5,     // Pitch: 0-9
        vol: 5,     // Volume: 0-15
        per: 3,     // Voice: 0-Female, 1-Male, 3-Du Xiao'er, 4-Du YaYa
        aue: 3      // Audio format: 3-mp3, 4-pcm-16k, 5-pcm-8k, 6-wav
      };
    const mergedOptions = { ...client.defaultOptions, ...defaultOptions };

    try {
        // Call the speech synthesis API
        const result = await client.text2audio(mergedOptions.tex, {
            lan: mergedOptions.lan,
            spd: mergedOptions.spd,
            pit: mergedOptions.pit,
            vol: mergedOptions.vol,
            per: mergedOptions.per,
            aue: mergedOptions.aue
        });
        
        // If it's audio data then save the file
        if (Buffer.isBuffer(result.data)) {
            const filePath = path.join(__dirname, 'audio', fileName);
            console.log(filePath)
            // Ensure directory exists
            fs.mkdirSync(path.dirname(filePath), { recursive: true });
            fs.writeFileSync(filePath, result.data);
            console.log('Speech synthesis successful, file saved to:', filePath);
        } else {
            // If it's an error message then output it
            console.error('Speech synthesis failed:', result);
        }
    } catch (error) {
        console.error('Request error:', error);
    }
}

// Middleware
app.use(cors());
app.use(express.json());
app.use(express.static('public'));
// app.use('/platform', express.static('platform'));
app.use('/audio', express.static('audio'));


// File upload configuration
const storage = multer.diskStorage({
  destination: (req, file, cb) => {
    const uploadDir = 'uploads/';
    if (!fs.existsSync(uploadDir)) {
      fs.mkdirSync(uploadDir, { recursive: true });
    }
    cb(null, uploadDir);
  },
  filename: (req, file, cb) => {
    const uniqueName = `${uuidv4()}${path.extname(file.originalname)}`;
    cb(null, uniqueName);
  }
});

const upload = multer({ storage });

// Memory storage for small files
const memoryStorage = multer.memoryStorage();
const memoryUpload = multer({ storage: memoryStorage });

// Speech recognition route
app.post('/api/speech-to-text', upload.single('audio'), async (req, res) => {
  try {
    if (!req.file) {
      return res.status(400).json({ error: 'Please upload an audio file' });
    }

    // Integrate different speech recognition services here
    const result = await transcribeWithWhisper(req.file.path);
    
    // Clean up the uploaded file
    fs.unlinkSync(req.file.path);
    
    res.json({
      success: true,
      text: result.text,
      language: result.language,
      duration: result.duration
    });
    
  } catch (error) {
    console.error('Speech recognition error:', error);
    res.status(500).json({ error: 'Speech recognition failed' });
  }
});

// Text to speech route
app.post('/api/text-to-speech', async (req, res) => {
  try {
    const { text, language = 'zh', speed = 1.0 } = req.body;
    
    if (!text) {
      return res.status(400).json({ error: 'Please enter the text to convert' });
    }

    const audioUrl = await generateSpeech(text, language, speed);
    
    res.json({
      success: true,
      audioUrl: audioUrl,
      text: text,
      language: language
    });
    
  } catch (error) {
    console.error('TTS error:', error);
    res.status(500).json({ error: 'Text to speech failed' });
  }
});

// List of supported languages
app.get('/api/languages', (req, res) => {
  const languages = [
    { code: 'zh', name: '中文' },
    { code: 'en', name: 'English' },
    { code: 'ja', name: '日本語' },
    { code: 'ko', name: '한국어' },
    { code: 'fr', name: 'フランス語' },
    { code: 'es', name: 'スペイン語' },
    { code: 'de', name: 'ドイツ語' },
    { code: 'it', name: 'イタリア語' }
  ];
  
  res.json(languages);
});

// Speech recognition function (example)
async function transcribeWithWhisper(filePath) {
  // Integrate OpenAI Whisper or other services here
  // Currently return mock data
  return {
    text: 'This is a mock speech recognition result',
    language: 'zh',
    duration: 5.0
  };
}

// Speech synthesis function
async function generateSpeech(text, language, speed) {
  const fileName = `~temp.mp3`;
  // Here you can integrate Google TTS, Azure TTS, or other services
  const audioFile = `audio/${fileName}`;
  
  await text2audio(text, fileName);
  
  return `http://localhost:${PORT}/${audioFile}`;
}

// Start the server
app.listen(PORT, () => {
  let ipAddress = getLocalIp();
  console.log(`Voice server running at http://${ipAddress}:${PORT}`);
  console.log(`Upload directory: ${path.join(__dirname, 'uploads')}`);
});