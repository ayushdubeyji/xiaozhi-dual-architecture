#pragma once

#include <stdint.h>

/**
 * @file board_pins.h
 * @brief Waveshare ESP32-S3-Zero Board Pinout & Compile-Time Static Assertions.
 *
 * Dedicated pin mapping for Distributed Xiaozhi Node + ST7735S 0.96" IPS Display + 28mm Camera Rotary:
 *  - USB Native D-/D+: GP19, GP20
 *  - Onboard Telemetry LED: GP21 (WS2812 RMT)
 *  - 16-LED Ringlight: GP10 (DI, powered from 5V pin 1)
 *  - Dual I2S MEMS Mics: GP4 (BCLK), GP5 (WS), GP6 (DIN)
 *  - Shared PTT/Click Switch: GP1 (Joystick SW + Mouse Wheel Click wired in parallel)
 *  - Analog Joystick ADC1: GP2 (VRx / CH1), GP3 (VRy / CH2)
 *  - 28mm Camera Rotary Shaft (Focus/Zoom Ring): GP7 (Phase A), GP9 (Phase B), COM GND
 *  - Haptic Feedback Motor: GP8 (15 kHz LEDC PWM)
 *  - ST7735S 0.96" IPS Mini Display:
 *      * SCK:  GP13 (SPI2 Clock)
 *      * MOSI: GP12 (SPI2 Master Out)
 *      * DC:   GP11 (Data/Command Control)
 *      * CS:   Tied to GND
 *      * RST:  Tied to 3V3 (or software reset)
 *      * BLK:  Tied to 3V3
 *  - Mouse Scroll Wheel (Backside SMD Pads):
 *      * Phase A: GP38 (Backside Pad)
 *      * Phase B: GP39 (Backside Pad)
 *      * Click SW: GP1 (Shared with Joystick SW)
 *  - Ripped Pad: GP17 (Isolated, strictly unused)
 */

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * 1. NATIVE HARDWARE USB (ESP32-S3 Internal PHY)
 * ========================================================================= */
#define BOARD_PIN_USB_DM            19  /*!< Native USB D- (GPIO 19) */
#define BOARD_PIN_USB_DP            20  /*!< Native USB D+ (GPIO 20) */

/* =========================================================================
 * 2. ONBOARD TELEMETRY & 16-LED RINGLIGHT
 * ========================================================================= */
#define BOARD_PIN_WS2812            21  /*!< Waveshare S3-Zero Onboard RGB LED (RMT backend) */
#define BOARD_PIN_RINGLIGHT         10  /*!< 16-LED Ringlight Data In (Powered from 5V pin 1) */
#define BOARD_RINGLIGHT_LEDS        16  /*!< 16 addressable RGB LEDs */

/* =========================================================================
 * 3. DUAL I2S MEMS MICROPHONES (INMP441 / ICS-43434)
 *    Left Mic  L/R wired to GND  -> Captured on Left Channel
 *    Right Mic L/R wired to 3.3V -> Captured on Right Channel
 * ========================================================================= */
#define BOARD_PIN_I2S_BCLK          4   /*!< I2S Bit Clock (Continuous) */
#define BOARD_PIN_I2S_WS            5   /*!< I2S Word Select / LRCLK (16 kHz) */
#define BOARD_PIN_I2S_DIN           6   /*!< I2S Serial Data In */

/* =========================================================================
 * 4. SHARED HARDWARE PTT & CLICK TRIGGER SWITCH
 *    Both Joystick Click SW and Mouse Wheel Click SW soldered in parallel to GP1.
 * ========================================================================= */
#define BOARD_PIN_PTT_BOOT          0   /*!< Onboard BOOT Button (Active LOW, internal pull-up) */
#define BOARD_PIN_PTT_EXT           1   /*!< Shared Header Pin GP1 (Active LOW, internal pull-up) */
#define BOARD_PIN_SHARED_SW         BOARD_PIN_PTT_EXT /*!< Shared Joystick SW + Mouse Wheel Click */
#define BOARD_PIN_JOY_SW            BOARD_PIN_PTT_EXT /*!< Joystick Click Switch (GP1) */
#define BOARD_PIN_MOUSE_SW          BOARD_PIN_PTT_EXT /*!< Mouse Wheel Click Switch (GP1) */

/* =========================================================================
 * 5. 28mm CAMERA ROTARY SHAFT (CONTINUOUS LENS FOCUS / ZOOM)
 *    Strictly on side header pins (Pin 18 and Pin 16).
 * ========================================================================= */
#define BOARD_PIN_CAM_ENC_A         7   /*!< 28mm Camera Rotary Phase A (GPIO 7, Pull-Up) */
#define BOARD_PIN_CAM_ENC_B         9   /*!< 28mm Camera Rotary Phase B (GPIO 9, Pull-Up) */

/* Backward compatibility aliases */
#define BOARD_PIN_HOLLOW_ENC_A      BOARD_PIN_CAM_ENC_A
#define BOARD_PIN_HOLLOW_ENC_B      BOARD_PIN_CAM_ENC_B

/* =========================================================================
 * 6. ST7735S 0.96" IPS DISPLAY (SPI2 / FSPI BUS ON SIDE HEADER)
 * ========================================================================= */
#define BOARD_PIN_LCD_SCK           13  /*!< ST7735S SPI SCL/Clock (GPIO 13) */
#define BOARD_PIN_LCD_MOSI          12  /*!< ST7735S SPI SDA/Data (GPIO 12) */
#define BOARD_PIN_LCD_DC            11  /*!< ST7735S Data/Command Control (GPIO 11) */
#define BOARD_PIN_LCD_CS            -1  /*!< ST7735S Chip Select (Hardwired to GND) */
#define BOARD_PIN_LCD_RST           -1  /*!< ST7735S Hardware Reset (Tied to 3V3 / Software Reset) */
#define BOARD_PIN_LCD_BLK           -1  /*!< ST7735S Backlight (Hardwired to 3V3) */

#define LCD_WIDTH                   80
#define LCD_HEIGHT                  160

/* =========================================================================
 * 7. MOUSE SCROLL WHEEL (MOVED TO BACKSIDE SMD PADS)
 * ========================================================================= */
#define BOARD_PIN_MOUSE_ENC_A       38  /*!< Mouse Scroll Phase A (Backside Pad GP38, Pull-Up) */
#define BOARD_PIN_MOUSE_ENC_B       39  /*!< Mouse Scroll Phase B (Backside Pad GP39, Pull-Up) */

/* Legacy aliases */
#define BOARD_PIN_ENC_A             BOARD_PIN_MOUSE_ENC_A
#define BOARD_PIN_ENC_B             BOARD_PIN_MOUSE_ENC_B

/* =========================================================================
 * 8. HARDWARE JOYSTICK ADC (WI-FI SAFE ADC1)
 * ========================================================================= */
#define BOARD_PIN_JOY_VRX           2   /*!< Analog Joystick VRx (ADC1_CH1) */
#define BOARD_PIN_JOY_VRY           3   /*!< Analog Joystick VRy (ADC1_CH2) */

/* =========================================================================
 * 9. HAPTIC FEEDBACK MOTOR (15 kHz LEDC PWM)
 * ========================================================================= */
#define BOARD_PIN_HAPTIC_PWM        8   /*!< Haptic motor PWM drive (GPIO 8) */

/* =========================================================================
 * 10. RIPPED PAD ISOLATION GUARD
 * ========================================================================= */
#define BOARD_PIN_RIPPED_UNUSED     17  /*!< Strictly isolated - physical pad ripped */

/* =========================================================================
 * 11. COMPILE-TIME PIN COLLISION STATIC ASSERTIONS
 * ========================================================================= */

/* USB PHY Pin Sanity */
_Static_assert(BOARD_PIN_USB_DM != BOARD_PIN_USB_DP, "USB D- and D+ pins must be distinct");

/* LED Isolation */
_Static_assert(BOARD_PIN_WS2812 != BOARD_PIN_USB_DM && BOARD_PIN_WS2812 != BOARD_PIN_USB_DP, "WS2812 collision with USB");
_Static_assert(BOARD_PIN_RINGLIGHT != BOARD_PIN_USB_DM && BOARD_PIN_RINGLIGHT != BOARD_PIN_USB_DP, "Ringlight collision with USB");
_Static_assert(BOARD_PIN_RINGLIGHT != BOARD_PIN_WS2812, "Ringlight collision with WS2812");

/* I2S Mics */
_Static_assert(BOARD_PIN_I2S_BCLK != BOARD_PIN_I2S_WS && BOARD_PIN_I2S_BCLK != BOARD_PIN_I2S_DIN, "I2S internal collision");
_Static_assert(BOARD_PIN_I2S_WS != BOARD_PIN_I2S_DIN, "I2S WS/DIN collision");
_Static_assert(BOARD_PIN_I2S_BCLK != BOARD_PIN_RINGLIGHT && BOARD_PIN_I2S_WS != BOARD_PIN_RINGLIGHT && BOARD_PIN_I2S_DIN != BOARD_PIN_RINGLIGHT, "I2S collision with Ringlight");

/* Joystick & PTT */
_Static_assert(BOARD_PIN_JOY_VRX != BOARD_PIN_JOY_VRY, "Joystick X and Y ADC pins must be distinct");
_Static_assert(BOARD_PIN_SHARED_SW != BOARD_PIN_JOY_VRX && BOARD_PIN_SHARED_SW != BOARD_PIN_JOY_VRY, "Shared click collision with Joystick ADC");

/* 28mm Camera Rotary */
_Static_assert(BOARD_PIN_CAM_ENC_A != BOARD_PIN_CAM_ENC_B, "Camera encoder phase collision");
_Static_assert(BOARD_PIN_CAM_ENC_A != BOARD_PIN_RINGLIGHT && BOARD_PIN_CAM_ENC_B != BOARD_PIN_RINGLIGHT, "Camera encoder collision with Ringlight");
_Static_assert(BOARD_PIN_CAM_ENC_A != BOARD_PIN_HAPTIC_PWM && BOARD_PIN_CAM_ENC_B != BOARD_PIN_HAPTIC_PWM, "Camera encoder collision with Haptics");

/* ST7735S Display Bus */
_Static_assert(BOARD_PIN_LCD_SCK != BOARD_PIN_LCD_MOSI, "LCD SCK and MOSI must be distinct");
_Static_assert(BOARD_PIN_LCD_SCK != BOARD_PIN_LCD_DC, "LCD SCK and DC must be distinct");
_Static_assert(BOARD_PIN_LCD_MOSI != BOARD_PIN_LCD_DC, "LCD MOSI and DC must be distinct");
_Static_assert(BOARD_PIN_LCD_SCK != BOARD_PIN_CAM_ENC_A && BOARD_PIN_LCD_SCK != BOARD_PIN_CAM_ENC_B, "LCD collision with Camera Encoder");
_Static_assert(BOARD_PIN_LCD_MOSI != BOARD_PIN_CAM_ENC_A && BOARD_PIN_LCD_MOSI != BOARD_PIN_CAM_ENC_B, "LCD collision with Camera Encoder");
_Static_assert(BOARD_PIN_LCD_DC != BOARD_PIN_CAM_ENC_A && BOARD_PIN_LCD_DC != BOARD_PIN_CAM_ENC_B, "LCD collision with Camera Encoder");

/* Mouse Scroll on Backside */
_Static_assert(BOARD_PIN_MOUSE_ENC_A != BOARD_PIN_MOUSE_ENC_B, "Mouse encoder phase collision");
_Static_assert(BOARD_PIN_MOUSE_ENC_A != BOARD_PIN_RIPPED_UNUSED && BOARD_PIN_MOUSE_ENC_B != BOARD_PIN_RIPPED_UNUSED, "Mouse encoder cannot use ripped GP17");

/* Haptic Motor */
_Static_assert(BOARD_PIN_HAPTIC_PWM != BOARD_PIN_RINGLIGHT, "Haptic PWM collision with Ringlight");
_Static_assert(BOARD_PIN_HAPTIC_PWM != BOARD_PIN_LCD_SCK && BOARD_PIN_HAPTIC_PWM != BOARD_PIN_LCD_MOSI && BOARD_PIN_HAPTIC_PWM != BOARD_PIN_LCD_DC, "Haptic PWM collision with LCD");

#ifdef __cplusplus
}
#endif
