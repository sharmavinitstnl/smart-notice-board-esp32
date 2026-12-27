// ---------------------------------------------------------
// SMART NOTICE BOARD USING ESP32 AND P10 LED DISPLAY
// ---------------------------------------------------------

// Include required libraries
#include <WiFi.h>              // Enables Wi-Fi connectivity for ESP32
#include <HTTPClient.h>        // Used to send HTTP requests to Firebase
#include <DMD32.h>             // Library to control P10 LED display
#include "fonts/Arial_black_16.h"  // Font style for displaying text

// ---------------------------------------------------------
// Wi-Fi and Firebase settings
// ---------------------------------------------------------
#include "secrets.h"  // Copy secrets.example.h to secrets.h and fill it in

// ---------------------------------------------------------
// P10 Display Configuration
// ---------------------------------------------------------
// Wiring (pins are set in the library file DMD32.h):
// OE=22, A=19, B=21, CLK=18, LAT=2, DATA=23, GND=GND
#define DISPLAYS_ACROSS 3    // Number of P10 LED panels connected horizontally
#define DISPLAYS_DOWN 1      // Number of P10 LED panels connected vertically
DMD dmd(DISPLAYS_ACROSS, DISPLAYS_DOWN);  // Create display object

// ---------------------------------------------------------
// Global Variables
// ---------------------------------------------------------
String currentNotice = "Welcome to smart notice board";  // Default notice text
String previousNotice = "";                               // Stores last notice for comparison
bool wifiConnected = false;                                // Tracks Wi-Fi connection status

unsigned long lastFetchTime = 0;               // Last time notice was fetched
const unsigned long FETCH_INTERVAL = 30000;    // Interval between notice fetches (30 sec)

int scrollPosition = 32 * DISPLAYS_ACROSS;     // Starting X-position for scrolling text
unsigned long lastScrollTime = 0;              // Tracks scrolling delay
const unsigned long SCROLL_DELAY = 85;         // Speed of text scrolling
bool shouldResetScroll = false;                // Flag to reset scrolling when notice changes

// Reconnect timer for Wi-Fi
unsigned long lastReconnectAttempt = 0;
const unsigned long RECONNECT_INTERVAL = 10000;  // Retry Wi-Fi every 10 seconds

// ---------------------------------------------------------
// Function Declarations
// ---------------------------------------------------------
void connectToWiFi();       // Connect ESP32 to Wi-Fi
void handleWiFi();          // Manage Wi-Fi reconnection and notice fetching
void fetchNotice();         // Fetch updated notice from Firebase
void displayScrollText();   // Display scrolling text on LED

// ---------------------------------------------------------
// Setup Function
// ---------------------------------------------------------
void setup() {
  Serial.begin(115200);           // Initialize serial monitor for debugging
  dmd.clearScreen(true);          // Clear display at startup
  dmd.selectFont(Arial_Black_16); // Set display font
  connectToWiFi();                // Establish initial Wi-Fi connection
}

// ---------------------------------------------------------
// Main Loop
// ---------------------------------------------------------
void loop() {
  dmd.scanDisplayBySPI();   // Continuously refresh LED pixels

  // Scroll text at fixed time interval
  if (millis() - lastScrollTime > SCROLL_DELAY) {
    displayScrollText();    // Function to scroll text
    lastScrollTime = millis();
  }

  // Check Wi-Fi connection after each scroll cycle
  if (scrollPosition == (32 * DISPLAYS_ACROSS)) {
    handleWiFi();
  }
}

// ---------------------------------------------------------
// Wi-Fi Functions
// ---------------------------------------------------------
void connectToWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);  // Start Wi-Fi connection
  Serial.print("Connecting");

  unsigned long startAttempt = millis();
  
  // Wait until connected or timeout occurs
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 8000) {
    dmd.scanDisplayBySPI();  // Keep refreshing display during connection attempt
    delay(200);
    Serial.print(".");
  }

  // If connected successfully
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected");
    wifiConnected = true;
    fetchNotice();           // Fetch the initial notice from Firebase
  } 
  // If connection fails
  else {
    Serial.println("\nFailed to connect");
    wifiConnected = false;
    currentNotice = "Department of EEE Welcomes You";  // Default offline message
    shouldResetScroll = true;  // Reset scrolling for default text
  }
}

// Handle Wi-Fi disconnection and reconnection
void handleWiFi() {
  if (WiFi.status() != WL_CONNECTED) {
    // If Wi-Fi disconnected, attempt reconnection after a delay
    if (millis() - lastReconnectAttempt > RECONNECT_INTERVAL) {
      Serial.println("Reconnecting WiFi...");
      connectToWiFi();
      lastReconnectAttempt = millis();
    }
  } else {
    // Fetch new notice periodically when Wi-Fi is connected
    if (millis() - lastFetchTime > FETCH_INTERVAL) {
      fetchNotice();
    }
  }
}

// ---------------------------------------------------------
// Firebase Data Fetch Function
// ---------------------------------------------------------
void fetchNotice() {
  if (WiFi.status() != WL_CONNECTED) return;  // Exit if Wi-Fi not connected

  HTTPClient http;              // Create HTTP client
  http.begin(FIREBASE_URL);     // Connect to Firebase database
  int httpCode = http.GET();    // Perform HTTP GET request

  // If HTTP response is OK
  if (httpCode == 200) {
    String payload = http.getString();  // Read response data
    payload.trim();                     // Remove extra spaces or newline

    // Remove quotation marks from JSON response
    if (payload.startsWith("\"")) payload = payload.substring(1, payload.length() - 1);

    // If valid and new notice is received, update display text
    if (payload.length() > 0 && payload != "null" && payload != currentNotice) {
      previousNotice = currentNotice;    // Save old notice
      currentNotice = payload;           // Update current notice
      shouldResetScroll = true;          // Restart scrolling
      Serial.println("New notice: " + currentNotice);
    }
  } 
  else {
    Serial.println("HTTP GET failed");   // Print error if request unsuccessful
  }

  http.end();                 // Close HTTP connection
  lastFetchTime = millis();   // Update last fetch timestamp
}

// ---------------------------------------------------------
// Display Function - Scroll Text with Border
// ---------------------------------------------------------
void displayScrollText() {
  dmd.clearScreen(true);  // Clear display before drawing new frame

  // Draw LED border for better visual appearance
  int w = 32 * DISPLAYS_ACROSS;   // Total width
  int h = 16 * DISPLAYS_DOWN;     // Total height

  // Top and bottom borders
  for (int x = 0; x < w; x++) {
    dmd.writePixel(x, 0, GRAPHICS_NORMAL, 1);
    dmd.writePixel(x, h - 1, GRAPHICS_NORMAL, 1);
  }

  // Left and right borders
  for (int y = 0; y < h; y++) {
    dmd.writePixel(0, y, GRAPHICS_NORMAL, 1);
    dmd.writePixel(w - 1, y, GRAPHICS_NORMAL, 1);
  }

  // Draw scrolling text message
  dmd.drawString(scrollPosition, 1, currentNotice.c_str(), currentNotice.length(), GRAPHICS_NORMAL);

  scrollPosition--;  // Move text left each iteration

  // Calculate text width and display width
  int textWidth = currentNotice.length() * 10;
  int displayWidth = 32 * DISPLAYS_ACROSS;

  // Reset scroll when text goes off-screen or new notice arrives
  if (shouldResetScroll || scrollPosition < -textWidth) {
    scrollPosition = displayWidth;
    shouldResetScroll = false;
  }
}
