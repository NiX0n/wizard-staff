#include <Adafruit_NeoPixel.h>

enum class ColorMode : uint8_t;
enum class EffectMode : uint8_t;

struct RGB
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

RGB colorToRGB(ColorMode color);
RGB invertRGB(RGB rgb);
uint32_t colorToInt32(ColorMode color);
const char* colorToString(ColorMode color);
const char* effectToString(EffectMode effect);

// ============================================================================
// Staff Menu Definitions
// ============================================================================

enum class ColorMode : uint8_t
{
    Off = 0,
    White,
    Rainbow,
    Red,
    Orange,
    Yellow,
    Green,
    Blue,
    Indigo,
    Violet,

    Count
};

enum class EffectMode : uint8_t
{
    Off = 0,
    Solid,
    Slow,
    Fast,
    Special,

    Count
};

constexpr uint8_t BLINK_INTERVAL_SLOW = 1000;
constexpr uint8_t BLINK_INTERVAL_FAST = 333;

// ============================================================================
// Hardware Configuration
// ============================================================================
// ============================================================================
// Keypad Configuration (Tinkercad Simulation)
// ============================================================================

// Matrix keypad connections
constexpr uint8_t KEYPAD_ROW_1_PIN = 2;
constexpr uint8_t KEYPAD_ROW_2_PIN = 3;
constexpr uint8_t KEYPAD_COL_1_PIN = 4;
constexpr uint8_t KEYPAD_COL_2_PIN = 5;

// Key assignments (top-left 2x2 matrix)
//
// Key 1 = Up
// Key 2 = Right
// Key 4 = Left
// Key 5 = Down
//
// Remaining keys are unused.

//
// Inputs
//
constexpr uint8_t DPAD_I2C_ADDRESS = 0x20;
constexpr uint8_t DPAD_BUTTON_REGISTER = 0x00;

// Active-low button values
constexpr uint8_t BUTTON_STATE_NONE   = 0xFF;
constexpr uint8_t BUTTON_STATE_UP     = 0xFE;
constexpr uint8_t BUTTON_STATE_DOWN   = 0xFD;
constexpr uint8_t BUTTON_STATE_RIGHT  = 0xFB;
constexpr uint8_t BUTTON_STATE_LEFT   = 0xF7;
constexpr uint8_t BUTTON_STATE_CENTER = 0xEF;

// Active-high 
constexpr uint8_t BUTTON_UP_MASK     = 0x01;
constexpr uint8_t BUTTON_DOWN_MASK   = 0x02;
constexpr uint8_t BUTTON_RIGHT_MASK  = 0x04;
constexpr uint8_t BUTTON_LEFT_MASK   = 0x08;
constexpr uint8_t BUTTON_CENTER_MASK = 0x10;

//
// Outputs
//
constexpr uint8_t N_NEOPIXEL = 20;
constexpr uint8_t NEOPIXEL_PIN = 6;
constexpr neoPixelType NEOPIXEL_TYPE = NEO_GRB + NEO_KHZ800;

Adafruit_NeoPixel strip(N_NEOPIXEL, NEOPIXEL_PIN, NEOPIXEL_TYPE);


// ============================================================================
// Application State
// ============================================================================

struct StaffState
{
    ColorMode color = ColorMode::Off;
    EffectMode effect = EffectMode::Off;
};

StaffState g_staffState;
boolean g_stateChanged = false;

// ============================================================================
// Helper Functions
// ============================================================================

RGB colorToRGB(ColorMode color)
{
    switch (color)
    {
        case ColorMode::Off:     return {0, 0, 0};
        case ColorMode::White:   return {0xFF, 0xFF, 0xFF};
        case ColorMode::Rainbow: return {0, 0, 0}; // Handled separately
        case ColorMode::Red:     return {0xFF, 0, 0};
        case ColorMode::Orange:  return {0xFF, 0x7F, 0};
        case ColorMode::Yellow:  return {0xFF, 0xFF, 0};
        case ColorMode::Green:   return {0, 0xFF, 0};
        case ColorMode::Blue:    return {0, 0, 0xFF};
        case ColorMode::Indigo:  return {0x4B, 0, 0x82};
        case ColorMode::Violet:  return {0x8F, 0, 0xFF};
        default:                 return {0, 0, 0};
    }
}

RGB invertRGB(RGB rgb)
{
    return {
        0x100 - rgb.red,
        0x100 - rgb.green,
        0x100 - rgb.blue
    };
}

uint32_t colorToInt32(ColorMode color)
{
    RGB rgb = colorToRGB(color);

    return strip.Color(rgb.red, rgb.green, rgb.blue);
}

const char* colorToString(ColorMode color)
{
    switch (color)
    {
        case ColorMode::Off:     return "Off";
        case ColorMode::White:   return "White";
        case ColorMode::Rainbow: return "Rainbow";
        case ColorMode::Red:     return "Red";
        case ColorMode::Orange:  return "Orange";
        case ColorMode::Yellow:  return "Yellow";
        case ColorMode::Green:   return "Green";
        case ColorMode::Blue:    return "Blue";
        case ColorMode::Indigo:  return "Indigo";
        case ColorMode::Violet:  return "Violet";
        default:                 return "Unknown";
    }
}

const char* effectToString(EffectMode effect)
{
    switch (effect)
    {
        case EffectMode::Off:     return "Off";
        case EffectMode::Solid:   return "Solid";
        case EffectMode::Slow:    return "Slow";
        case EffectMode::Fast:    return "Fast";
        case EffectMode::Special: return "Special";
        default:                  return "Unknown";
    }
}


void printCurrentSelection()
{
    Serial.print("Color: ");
    Serial.print(colorToString(g_staffState.color));

    Serial.print(" | Effect: ");
    Serial.println(effectToString(g_staffState.effect));
}

// ============================================================================
// D-Pad Access
// ============================================================================

uint8_t readDPadState()
{
    uint8_t buttonState = BUTTON_STATE_NONE;

    // Scan row 1
    digitalWrite(KEYPAD_ROW_1_PIN, LOW);
    digitalWrite(KEYPAD_ROW_2_PIN, HIGH);

    if (digitalRead(KEYPAD_COL_1_PIN) == LOW)
    {
        buttonState &= ~BUTTON_UP_MASK;
    }

    if (digitalRead(KEYPAD_COL_2_PIN) == LOW)
    {
        buttonState &= ~BUTTON_RIGHT_MASK;
    }

    // Scan row 2
    digitalWrite(KEYPAD_ROW_1_PIN, HIGH);
    digitalWrite(KEYPAD_ROW_2_PIN, LOW);

    if (digitalRead(KEYPAD_COL_1_PIN) == LOW)
    {
        buttonState &= ~BUTTON_LEFT_MASK;
    }

    if (digitalRead(KEYPAD_COL_2_PIN) == LOW)
    {
        buttonState &= ~BUTTON_DOWN_MASK;
    }

    // Return both rows to their inactive state
    digitalWrite(KEYPAD_ROW_1_PIN, HIGH);
    digitalWrite(KEYPAD_ROW_2_PIN, HIGH);

    return buttonState;
}

// ============================================================================
// Event Handling
// ============================================================================

void onLeftPressed()
{
    uint8_t value = static_cast<uint8_t>(g_staffState.color);

    if (value > 0)
    {
        --value;
        g_staffState.color = static_cast<ColorMode>(value);
        g_stateChanged = true;
    }
}

void onRightPressed()
{
    uint8_t value = static_cast<uint8_t>(g_staffState.color);

    uint8_t maximum =
        static_cast<uint8_t>(ColorMode::Count) - 1;

    if (value < maximum)
    {
        ++value;
        g_staffState.color = static_cast<ColorMode>(value);
        g_stateChanged = true;
    }
}

void onDownPressed()
{
    uint8_t value = static_cast<uint8_t>(g_staffState.effect);

    if (value > 0)
    {
        --value;
        g_staffState.effect = static_cast<EffectMode>(value);
        g_stateChanged = true;
    }
}

void onUpPressed()
{
    uint8_t value = static_cast<uint8_t>(g_staffState.effect);

    uint8_t maximum =
        static_cast<uint8_t>(EffectMode::Count) - 1;

    if (value < maximum)
    {
        ++value;
        g_staffState.effect = static_cast<EffectMode>(value);
        g_stateChanged = true;
    }
}

void onCenterPressed()
{
    Serial.println("Center button pressed (unassigned)");
}

// ============================================================================
// Input Processing
// ============================================================================

void processInput()
{
    static uint8_t previousState = 0;

    uint8_t currentState = ~readDPadState();

    uint8_t changed = currentState ^ previousState;
    uint8_t pressed = changed & currentState;

    previousState = currentState;

    if (pressed & BUTTON_UP_MASK)
    {
        onUpPressed();
    }

    if (pressed & BUTTON_DOWN_MASK)
    {
        onDownPressed();
    }

    if (pressed & BUTTON_LEFT_MASK)
    {
        onLeftPressed();
    }

    if (pressed & BUTTON_RIGHT_MASK)
    {
        onRightPressed();
    }

    if (pressed & BUTTON_CENTER_MASK)
    {
        onCenterPressed();
    }

    if(g_stateChanged)
    {
        printCurrentSelection();
    }
}

// ============================================================================
// Effect Engine Stub
// ============================================================================

void updateEffects()
{
    // Empty for now.
    //
    // Eventually this function will:
    //   - Update animation timers
    //   - Compute NeoPixel colors
    //   - Push frames to the LEDs
    //
    // It should remain completely independent
    // from how button inputs are processed.
    switch(g_staffState.effect)
    {
        case EffectMode::Solid:
            updateEffectSolid();
            break;
        case EffectMode::Slow:
            updateEffectBlink(BLINK_INTERVAL_SLOW);
            break;
        case EffectMode::Fast:
            updateEffectBlink(BLINK_INTERVAL_FAST);
            break;
        case EffectMode::Special:
            if(g_staffState.color == ColorMode::Rainbow)
            {
                updateEffectSpecialRainbow();
            }
            else
            {
                updateEffectSpecial();
            }
            break;
        case EffectMode::Off:
        default:
            updateEffectOff();
            break;
    }
}

void updateEffectOff()
{
    if(!g_stateChanged) return;
    strip.clear();
    strip.show();
}

void updateEffectSolid()
{
    if(!g_stateChanged) return;
    if(g_staffState.color == ColorMode::Rainbow)
    {
        strip.rainbow();
    }
    else
    {
        strip.fill(colorToInt32(g_staffState.color));
    }
    strip.show();
}

void updateEffectBlink(uint32_t blinkInterval)
{
    static uint32_t lastToggle = 0;
    static bool state = false;

    if (millis() - lastToggle >= blinkInterval)
    {
        lastToggle = millis();
        state = !state;
        g_stateChanged = true;
    }

    if(!g_stateChanged) return;

    if(state)
    {
        updateEffectSolid();
    }
    else
    {
        updateEffectOff();
    }
}

void updateEffectSpecial()
{
    static constexpr uint32_t blinkInterval = BLINK_INTERVAL_SLOW;
    static uint32_t lastToggle = 0;
    static bool state = false;

    if (millis() - lastToggle >= blinkInterval)
    {
        lastToggle = millis();
        state = !state;
        g_stateChanged = true;
    }

    if(!g_stateChanged) return;

    RGB rgb = colorToRGB(g_staffState.color);
    if(state)
    {
        rgb = invertRGB(rgb);
    }
    
    strip.fill(strip.Color(rgb.red, rgb.green, rgb.blue));
    strip.show();
}

void updateEffectSpecialRainbow()
{
    static uint32_t lastChange = 0;
    static constexpr uint32_t changeInterval = 100;
    static uint16_t firstHue = 0;
    static constexpr uint16_t hueIncrement = 0x10000 / N_NEOPIXEL;

    if (millis() - lastChange >= changeInterval)
    {
        lastChange = millis();
        firstHue += hueIncrement;
        g_stateChanged = true;
    }

    if (!g_stateChanged)
        return;

    strip.rainbow(firstHue);
    strip.show();
}

// ============================================================================
// Arduino Entry Points
// ============================================================================

void setup()
{
    Serial.begin(115200);

    while (!Serial)
    {
        delay(10);
    }

    // Initialize keypad rows as outputs
    pinMode(KEYPAD_ROW_1_PIN, OUTPUT);
    pinMode(KEYPAD_ROW_2_PIN, OUTPUT);

    // Rows inactive by default
    digitalWrite(KEYPAD_ROW_1_PIN, HIGH);
    digitalWrite(KEYPAD_ROW_2_PIN, HIGH);

    // Initialize columns with internal pull-ups
    pinMode(KEYPAD_COL_1_PIN, INPUT_PULLUP);
    pinMode(KEYPAD_COL_2_PIN, INPUT_PULLUP);

    Serial.println();
    Serial.println("Wizard Staff - TinkerCAD Demo");
    Serial.println("-----------------------------");

    printCurrentSelection();

    strip.begin();
    strip.clear();
    strip.show();

    Serial.println("LEDs Engaged!");
}

void loop()
{
    processInput();
    updateEffects();
    // reset state for next loop
    g_stateChanged = false;
}
