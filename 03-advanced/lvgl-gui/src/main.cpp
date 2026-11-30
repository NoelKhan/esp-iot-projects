/**
 * LVGL GUI Framework Demo
 * Professional touchscreen UI
 * Works with ILI9341, ST7789, etc.
 */

#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>

// ============ CONFIGURATION ============
// TFT_eSPI is configured via User_Setup.h
// Common setup for ILI9341 2.4" 320x240

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

// Touch pins (if using XPT2046)
#define TOUCH_CS 21
#define TOUCH_IRQ 27

// ============ GLOBALS ============
TFT_eSPI tft = TFT_eSPI();

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[SCREEN_WIDTH * 10];

// UI elements
lv_obj_t *tempLabel;
lv_obj_t *humLabel;
lv_obj_t *tempArc;
lv_obj_t *statusLabel;

// Simulated sensor data
float temperature = 22.5;
float humidity = 55.0;
bool ledState = false;
bool fanState = false;

// ============ LVGL DISPLAY DRIVER ============
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);
  
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors((uint16_t*)&color_p->full, w * h, true);
  tft.endWrite();
  
  lv_disp_flush_ready(disp);
}

// ============ TOUCH INPUT DRIVER ============
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
  uint16_t touchX, touchY;
  bool touched = tft.getTouch(&touchX, &touchY, 600);
  
  if (!touched) {
    data->state = LV_INDEV_STATE_REL;
  } else {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = touchX;
    data->point.y = touchY;
  }
}

// ============ UI CALLBACKS ============
static void slider_event_cb(lv_event_t *e) {
  lv_obj_t *slider = lv_event_get_target(e);
  int value = lv_slider_get_value(slider);
  Serial.printf("Slider: %d\n", value);
}

static void led_btn_event_cb(lv_event_t *e) {
  ledState = !ledState;
  lv_obj_t *btn = lv_event_get_target(e);
  lv_obj_t *label = lv_obj_get_child(btn, 0);
  
  if (ledState) {
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x27ae60), 0);
    lv_label_set_text(label, LV_SYMBOL_OK " LED ON");
  } else {
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x7f8c8d), 0);
    lv_label_set_text(label, LV_SYMBOL_CLOSE " LED OFF");
  }
  
  Serial.printf("LED: %s\n", ledState ? "ON" : "OFF");
}

static void fan_btn_event_cb(lv_event_t *e) {
  fanState = !fanState;
  lv_obj_t *btn = lv_event_get_target(e);
  lv_obj_t *label = lv_obj_get_child(btn, 0);
  
  if (fanState) {
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x3498db), 0);
    lv_label_set_text(label, LV_SYMBOL_REFRESH " FAN ON");
  } else {
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x7f8c8d), 0);
    lv_label_set_text(label, LV_SYMBOL_CLOSE " FAN OFF");
  }
  
  Serial.printf("Fan: %s\n", fanState ? "ON" : "OFF");
}

// ============ CREATE UI ============
void createUI() {
  // Set dark theme
  lv_obj_set_style_bg_color(lv_scr_act(), lv_color_hex(0x1a1a2e), 0);
  
  // ===== Header =====
  lv_obj_t *header = lv_obj_create(lv_scr_act());
  lv_obj_set_size(header, SCREEN_WIDTH, 40);
  lv_obj_set_pos(header, 0, 0);
  lv_obj_set_style_bg_color(header, lv_color_hex(0x16213e), 0);
  lv_obj_set_style_border_width(header, 0, 0);
  lv_obj_set_style_radius(header, 0, 0);
  
  lv_obj_t *titleLabel = lv_label_create(header);
  lv_label_set_text(titleLabel, LV_SYMBOL_HOME " Smart Home");
  lv_obj_set_style_text_color(titleLabel, lv_color_white(), 0);
  lv_obj_center(titleLabel);
  
  // ===== Temperature Arc =====
  tempArc = lv_arc_create(lv_scr_act());
  lv_obj_set_size(tempArc, 100, 100);
  lv_obj_set_pos(tempArc, 20, 55);
  lv_arc_set_rotation(tempArc, 135);
  lv_arc_set_bg_angles(tempArc, 0, 270);
  lv_arc_set_range(tempArc, 0, 50);
  lv_arc_set_value(tempArc, (int)temperature);
  lv_obj_remove_style(tempArc, NULL, LV_PART_KNOB);
  lv_obj_set_style_arc_color(tempArc, lv_color_hex(0xe74c3c), LV_PART_INDICATOR);
  lv_obj_set_style_arc_width(tempArc, 10, LV_PART_MAIN);
  lv_obj_set_style_arc_width(tempArc, 10, LV_PART_INDICATOR);
  
  tempLabel = lv_label_create(tempArc);
  lv_label_set_text_fmt(tempLabel, "%.1f°C", temperature);
  lv_obj_set_style_text_font(tempLabel, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(tempLabel, lv_color_white(), 0);
  lv_obj_center(tempLabel);
  
  lv_obj_t *tempTitle = lv_label_create(lv_scr_act());
  lv_label_set_text(tempTitle, "Temperature");
  lv_obj_set_style_text_color(tempTitle, lv_color_hex(0x888888), 0);
  lv_obj_set_pos(tempTitle, 35, 160);
  
  // ===== Humidity Display =====
  lv_obj_t *humBox = lv_obj_create(lv_scr_act());
  lv_obj_set_size(humBox, 100, 80);
  lv_obj_set_pos(humBox, 140, 60);
  lv_obj_set_style_bg_color(humBox, lv_color_hex(0x16213e), 0);
  lv_obj_set_style_border_color(humBox, lv_color_hex(0x3498db), 0);
  lv_obj_set_style_radius(humBox, 10, 0);
  
  lv_obj_t *humIcon = lv_label_create(humBox);
  lv_label_set_text(humIcon, LV_SYMBOL_TINT);
  lv_obj_set_style_text_color(humIcon, lv_color_hex(0x3498db), 0);
  lv_obj_set_style_text_font(humIcon, &lv_font_montserrat_20, 0);
  lv_obj_align(humIcon, LV_ALIGN_TOP_MID, 0, 5);
  
  humLabel = lv_label_create(humBox);
  lv_label_set_text_fmt(humLabel, "%.0f%%", humidity);
  lv_obj_set_style_text_font(humLabel, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(humLabel, lv_color_white(), 0);
  lv_obj_align(humLabel, LV_ALIGN_BOTTOM_MID, 0, -10);
  
  // ===== Control Buttons =====
  // LED Button
  lv_obj_t *ledBtn = lv_btn_create(lv_scr_act());
  lv_obj_set_size(ledBtn, 70, 70);
  lv_obj_set_pos(ledBtn, 250, 55);
  lv_obj_set_style_bg_color(ledBtn, lv_color_hex(0x7f8c8d), 0);
  lv_obj_set_style_radius(ledBtn, 10, 0);
  lv_obj_add_event_cb(ledBtn, led_btn_event_cb, LV_EVENT_CLICKED, NULL);
  
  lv_obj_t *ledLabel = lv_label_create(ledBtn);
  lv_label_set_text(ledLabel, LV_SYMBOL_CLOSE "\nLED OFF");
  lv_obj_set_style_text_align(ledLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(ledLabel);
  
  // Fan Button
  lv_obj_t *fanBtn = lv_btn_create(lv_scr_act());
  lv_obj_set_size(fanBtn, 70, 70);
  lv_obj_set_pos(fanBtn, 250, 135);
  lv_obj_set_style_bg_color(fanBtn, lv_color_hex(0x7f8c8d), 0);
  lv_obj_set_style_radius(fanBtn, 10, 0);
  lv_obj_add_event_cb(fanBtn, fan_btn_event_cb, LV_EVENT_CLICKED, NULL);
  
  lv_obj_t *fanLabel = lv_label_create(fanBtn);
  lv_label_set_text(fanLabel, LV_SYMBOL_CLOSE "\nFAN OFF");
  lv_obj_set_style_text_align(fanLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(fanLabel);
  
  // ===== Status Bar =====
  lv_obj_t *statusBar = lv_obj_create(lv_scr_act());
  lv_obj_set_size(statusBar, SCREEN_WIDTH, 30);
  lv_obj_set_pos(statusBar, 0, SCREEN_HEIGHT - 30);
  lv_obj_set_style_bg_color(statusBar, lv_color_hex(0x16213e), 0);
  lv_obj_set_style_border_width(statusBar, 0, 0);
  lv_obj_set_style_radius(statusBar, 0, 0);
  
  statusLabel = lv_label_create(statusBar);
  lv_label_set_text(statusLabel, LV_SYMBOL_WIFI " Connected | " LV_SYMBOL_BATTERY_FULL " 100%");
  lv_obj_set_style_text_color(statusLabel, lv_color_hex(0x888888), 0);
  lv_obj_center(statusLabel);
}

// ============ UPDATE DATA ============
void updateSensorData() {
  // Simulate sensor changes
  temperature = 22.0 + random(-20, 30) / 10.0;
  humidity = 55.0 + random(-100, 100) / 10.0;
  
  // Update UI
  lv_label_set_text_fmt(tempLabel, "%.1f°C", temperature);
  lv_arc_set_value(tempArc, (int)temperature);
  lv_label_set_text_fmt(humLabel, "%.0f%%", humidity);
  
  // Change arc color based on temperature
  if (temperature > 30) {
    lv_obj_set_style_arc_color(tempArc, lv_color_hex(0xe74c3c), LV_PART_INDICATOR);
  } else if (temperature < 18) {
    lv_obj_set_style_arc_color(tempArc, lv_color_hex(0x3498db), LV_PART_INDICATOR);
  } else {
    lv_obj_set_style_arc_color(tempArc, lv_color_hex(0x27ae60), LV_PART_INDICATOR);
  }
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n🖥️ LVGL GUI Demo");
  Serial.println("=================\n");
  
  // Initialize display
  tft.begin();
  tft.setRotation(1);  // Landscape
  tft.fillScreen(TFT_BLACK);
  
  // Touch calibration (run TFT_eSPI calibration sketch first)
  uint16_t calData[5] = {275, 3620, 264, 3532, 1};
  tft.setTouch(calData);
  
  Serial.println("✅ Display initialized");
  
  // Initialize LVGL
  lv_init();
  
  // Initialize display buffer
  lv_disp_draw_buf_init(&draw_buf, buf, NULL, SCREEN_WIDTH * 10);
  
  // Initialize display driver
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_WIDTH;
  disp_drv.ver_res = SCREEN_HEIGHT;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);
  
  // Initialize input driver (touch)
  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);
  
  Serial.println("✅ LVGL initialized");
  
  // Create UI
  createUI();
  
  Serial.println("✅ UI created");
  Serial.println("\n🖥️ Touch the buttons to control!");
}

// ============ LOOP ============
void loop() {
  // Handle LVGL
  lv_timer_handler();
  
  // Update sensor data periodically
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate >= 3000) {
    lastUpdate = millis();
    updateSensorData();
  }
  
  delay(5);
}
