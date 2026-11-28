#define DEBUG 1  // Set to 0 to disable all logging

// Serial device for logging. On the C3 this is the native USB
// (USB_CDC_ON_BOOT=1, /dev/ttyACM0); on the ESP32 it is UART0 behind the
// board's USB-serial chip (/dev/ttyUSB0)
#define LOG_DEVICE Serial

#if DEBUG
  // Never block on USB: wait at most 1.5 s for a host at boot, and drop log
  // output (instead of stalling 100 ms per write) when nobody is reading
  #if ARDUINO_USB_CDC_ON_BOOT
  #define LOG_INIT(baud_rate) do { \
      LOG_DEVICE.setTxTimeoutMs(0); \
      LOG_DEVICE.begin(baud_rate); \
      unsigned long _t0 = millis(); \
      while (!LOG_DEVICE && millis() - _t0 < 1500) { delay(10); } \
    } while(0)
  #else
  #define LOG_INIT(baud_rate) do { LOG_DEVICE.begin(baud_rate); } while(0)
  #endif
  
  #define LOG_PRINT(message) LOG_DEVICE.print(message)
  #define LOG_PRINTLN(message) LOG_DEVICE.println(message)
  
  #define LOG_PRINT_F(message) LOG_DEVICE.print(F(message))
  #define LOG_PRINTLN_F(message) LOG_DEVICE.println(F(message))
  
  #define LOG_PRINTF(format, ...) LOG_DEVICE.printf(format, ##__VA_ARGS__)
  
  #define LOG_ERROR(message) do { LOG_PRINT_F("[ERROR] "); LOG_PRINTLN(message); } while(0)
  #define LOG_WARNING(message) do { LOG_PRINT_F("[WARNING] "); LOG_PRINTLN(message); } while(0)
  #define LOG_INFO(message) do { LOG_PRINT_F("[INFO] "); LOG_PRINTLN(message); } while(0)
  #define LOG_DEBUG(message) do { LOG_PRINT_F("[DEBUG] "); LOG_PRINTLN(message); } while(0)
  
  #define LOG_ERROR_F(format, ...) do { LOG_PRINT_F("[ERROR] "); LOG_PRINTF(format, ##__VA_ARGS__); LOG_PRINTLN(""); } while(0)
  #define LOG_WARNING_F(format, ...) do { LOG_PRINT_F("[WARNING] "); LOG_PRINTF(format, ##__VA_ARGS__); LOG_PRINTLN(""); } while(0)
  #define LOG_INFO_F(format, ...) do { LOG_PRINT_F("[INFO] "); LOG_PRINTF(format, ##__VA_ARGS__); LOG_PRINTLN(""); } while(0)
  #define LOG_DEBUG_F(format, ...) do { LOG_PRINT_F("[DEBUG] "); LOG_PRINTF(format, ##__VA_ARGS__); LOG_PRINTLN(""); } while(0)
#else
  #define LOG_INIT(baud_rate)
  #define LOG_PRINT(message)
  #define LOG_PRINTLN(message)
  #define LOG_PRINT_F(message)
  #define LOG_PRINTLN_F(message)
  #define LOG_PRINTF(format, ...)
  #define LOG_ERROR(message)
  #define LOG_WARNING(message)
  #define LOG_INFO(message)
  #define LOG_DEBUG(message)
  #define LOG_ERROR_F(format, ...)
  #define LOG_WARNING_F(format, ...)
  #define LOG_INFO_F(format, ...)
  #define LOG_DEBUG_F(format, ...)
#endif