/********************************************************************************************************
 * @file    SoftwareKey.cpp
 *
 * @brief   This is the source file for Arduino SDK
 *
 * @author  Platform Group
 * @date    2026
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
    
#include "SoftwareKey.h"
#include "Arduino.h"

#define KEY_LONG_PRESS_MS       1000    // hold time before the long press fires
#define KEY_LONG_PRESS_REPEAT   200     // repeat period while the key is held

/**
 * @brief      Constructor for SoftwareKey class.
 * @param[in]  pin - The GPIO pin number connected to the key.
 * @param[in]  onDown - Callback function triggered when the key is pressed down.
 * @param[in]  onUp - Callback function triggered when the key is released.
 */
SoftwareKey::SoftwareKey(uint8_t pin, callbackFunc onDown, callbackFunc onUp) : onDown(onDown), onUp(onUp), onLongPress(0), pin(pin) {
    timeRef = 0;
    pressTime = 0;
    repeatTime = 0;
    longPressMs = KEY_LONG_PRESS_MS;
    longPressRepeatMs = KEY_LONG_PRESS_REPEAT;
    value = 0xff;
    bgHandle = 0;
    pinMode(pin, INPUT_PULLUP); // Initialize pin with internal pull-up resistor
}

SoftwareKey::~SoftwareKey() {
    stop();
}

/**
 * @brief      Handles key event processing.
 *             Reads the pin state periodically and detects key press/release events.
 *             When the key is held longer than the long press time, the long press
 *             callback is triggered once and then repeated every repeat period.
 */
void SoftwareKey::handleEvent() {
    if((uint32_t)(millis() - timeRef) > 5) {
        value <<= 1;
        value |= digitalRead(pin);

        // Detect key down event (0xf0 = 11110000 in binary)
        if(value == 0xf0) {
            pressTime = millis();
            repeatTime = 0;
            if(onDown) onDown();
        }
        // Detect key up event (0x0f = 00001111 in binary)
        else if(value == 0x0f) {
            repeatTime = 0;
            if(onUp) onUp();
        }
        // Detect key hold event (0x00 = key is kept pressed)
        else if((value == 0x00) && onLongPress) {
            uint32_t now = millis();
            if((uint32_t)(now - pressTime) >= longPressMs) {
                if((repeatTime == 0) || ((uint32_t)(now - repeatTime) >= longPressRepeatMs)) {
                    repeatTime = now;
                    onLongPress();
                }
            }
        }

        timeRef = millis();
    }
}

/**
 * @brief      Runs the key in background, the background task calls handleEvent()
 *             periodically so the sketch does not have to poll it in loop().
 */
static void softwareKeyEventHandler(void *para) {
    ((SoftwareKey *)para)->handleEvent();
}

/**
 * @brief      Registers handleEvent() in the background task.
 */
void SoftwareKey::start() {
    if(!bgHandle) {
        bgHandle = Task.createTask(softwareKeyEventHandler, this);
    }
}

/**
 * @brief      Unregisters handleEvent() from the background task.
 */
void SoftwareKey::stop() {
    if(bgHandle) {
        Task.deleteTask(bgHandle);
        bgHandle = 0;
    }
}

/**
 * @brief      Sets the callback function for key down event.
 * @param[in]  onDown - The callback function to be called when key is pressed.
 */
void SoftwareKey::setDownCallback(callbackFunc onDown) {
    this->onDown = onDown;
}

/**
 * @brief      Sets the callback function for key up event.
 * @param[in]  onUp - The callback function to be called when the key is released.
 */
void SoftwareKey::setUpCallback(callbackFunc onUp) {
    this->onUp = onUp;
}

/**
 * @brief      Sets the callback function for key long press event.
 * @param[in]  onLongPress - The callback function to be called when the key is held.
 */
void SoftwareKey::setLongPressCallback(callbackFunc onLongPress) {
    this->onLongPress = onLongPress;
}

/**
 * @brief      Sets the long press timing.
 * @param[in]  long_press_ms - Hold time before the long press fires.
 * @param[in]  repeat_ms - Repeat period while the key is kept pressed.
 */
void SoftwareKey::setLongPressTime(uint32_t long_press_ms, uint32_t repeat_ms) {
    longPressMs = long_press_ms;
    longPressRepeatMs = (repeat_ms == 0) ? 1 : repeat_ms;
}


