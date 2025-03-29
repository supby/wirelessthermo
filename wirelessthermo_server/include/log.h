#define DEBUG 1  // Set to 0 to disable all logging

// Serial device for logging
#define LOG_DEVICE Serial0

#if DEBUG
  #define LOG_INIT(baud_rate) do { LOG_DEVICE.begin(baud_rate); while(!LOG_DEVICE){} } while(0)
  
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