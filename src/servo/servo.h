#pragma once
#include <ESP32Servo.h>

Servo wristServo;

/**
 * Mimics a waving hand motion on a servo.
 *
 * @param pin         GPIO pin the servo is attached to
 * @param centerAngle Neutral/rest position (degrees)
 * @param waveAngle   How far to swing each side of center (degrees)
 * @param waves       Number of full wave cycles
 * @param speedMs     Delay (ms) between each 1° step — lower = faster
 */
void waveHand(int pin,
              int centerAngle = 90,
              int waveAngle = 30,
              int waves = 3,
              int speedMs = 5)
{
    wristServo.attach(pin);

    int minAngle = centerAngle - waveAngle;
    int maxAngle = centerAngle + waveAngle;

    // Move to starting position smoothly
    wristServo.write(centerAngle);
    delay(300);

    for (int i = 0; i < waves; i++)
    {
        // Swing to one side
        for (int angle = centerAngle; angle <= maxAngle; angle++)
        {
            wristServo.write(angle);
            delay(speedMs);
        }
        // Swing to other side
        for (int angle = maxAngle; angle >= minAngle; angle--)
        {
            wristServo.write(angle);
            delay(speedMs);
        }
        // Return to center
        for (int angle = minAngle; angle <= centerAngle; angle++)
        {
            wristServo.write(angle);
            delay(speedMs);
        }
    }

    wristServo.detach();
}
