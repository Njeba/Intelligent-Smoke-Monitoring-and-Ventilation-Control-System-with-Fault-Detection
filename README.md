# Intelligent Smoke Monitoring and Ventilation Control System

## Overview

This project is a microcontroller-based intelligent ventilation and smoke monitoring system designed for real-time air quality monitoring and adaptive airflow control. The system combines gas sensing, PWM-controlled dual fans, tachometer feedback, and fault detection to create a reliable closed-loop ventilation platform.

The project was developed to demonstrate practical applications of embedded systems, control engineering, and intelligent ventilation strategies in safety-critical environments.

---

## Features

* Real-time gas monitoring using analog gas sensors
* Intelligent ventilation control using a Finite State Machine (FSM)
* PWM-based dual fan speed control
* Interrupt-based RPM monitoring for both fans
* Fan fault detection using tachometer feedback
* Automatic and manual operating modes
* Hysteresis-based control for stability
* Emergency override mode at critical gas levels
* Non-blocking timing using `millis()`
* LCD status display
* Audible and visual alarm indicators
* Series fan configuration for increased pressure and airflow efficiency

---

## System Architecture

The system continuously monitors gas concentration levels and dynamically adjusts ventilation performance according to predefined operating states.

### Operating States

* OFF
* LOW
* MEDIUM
* HIGH

A Finite State Machine (FSM) manages transitions between states to ensure predictable and stable behaviour.

---

## Hardware Components

### Microcontroller

* Arduino Uno

### Sensors

* MQ-series gas sensor

### Actuators

* Two PWM-controlled axial fans
* Buzzer
* RGB status LEDs

### Display

* 16x2 I2C LCD

### Feedback System

* Dual tachometer RPM feedback using hardware interrupts

---

## Control Strategy

### Finite State Machine (FSM)

The ventilation system is structured using a state-machine approach. This simplifies control logic while improving robustness and reliability.

### Hysteresis Control

Hysteresis prevents rapid oscillation between states caused by fluctuating sensor readings.

Example:

* Fan speed increases at a higher threshold
* Fan speed decreases only after readings fall significantly lower

This creates stable operation near threshold boundaries.

### Non-Blocking Timing

The system uses `millis()` instead of delay-based timing. This allows multiple processes to operate simultaneously, including:

* Gas monitoring
* Fan RPM measurement
* Fault detection
* LCD updates
* Button handling

---

## RPM Measurement

Fan speed is monitored using interrupt-based tachometer feedback.

### Benefits

* Accurate real-time RPM calculation
* No blocking of the main control loop
* Improved responsiveness
* Enables fault detection

---

## Fault Detection

The system compares measured RPM values against expected thresholds for each operating state.

Faults detected include:

* Fan stall
* Underperforming fan
* Mechanical failure

When a fault is detected:

* Fault messages are displayed on the LCD
* Alerts can be triggered
* Safety mechanisms remain active

---

## Emergency Override

If gas concentration exceeds critical safety levels:

* Fans are forced to maximum ventilation
* Visual warning indicators activate
* Audible alarms activate
* Manual control is overridden

This ensures occupant safety has priority over user settings.

---

## Manual and Automatic Modes

### Automatic Mode

Ventilation adjusts dynamically according to sensor readings.

### Manual Mode

Users can manually select fan levels using a push button.

The system automatically returns to automatic mode after shutdown conditions are met.

---

## Fan Configuration

The system uses two axial fans connected in series.

### Advantages

* Increased static pressure
* Improved smoke extraction performance
* Better airflow through restrictive duct systems

This design choice was influenced by research into airflow dynamics and multi-stage fan systems.

---

## Software Design Highlights

### Techniques Used

* Interrupt-based programming
* PWM motor control
* State-machine architecture
* Hysteresis thresholds
* Real-time monitoring
* Embedded fault detection
* Non-blocking multitasking

---

## Example Applications

* Smart building ventilation
* Smoke extraction systems
* Indoor air quality monitoring
* Industrial ventilation safety systems
* Embedded control system research
* HVAC control prototypes

---

## Future Improvements

Potential future developments include:

* IoT/cloud connectivity
* Mobile monitoring dashboard
* Multi-sensor fusion
* PID or adaptive airflow control
* Predictive maintenance analytics
* Wireless communication
* Data logging and trend analysis
* Industrial communication protocols
* Air particulate monitoring (PM sensors)

---

## Research Background

This project was influenced by research into:

* Intelligent ventilation systems
* Indoor air quality control
* Demand-controlled ventilation
* Airflow dynamics
* Multi-stage fan systems
* Embedded safety systems

---

## Skills Demonstrated

* Embedded systems programming
* Real-time system design
* Control engineering
* Fault diagnosis
* Sensor integration
* PWM motor control
* Hardware/software integration
* Intelligent ventilation design

---

## Author

Junior Njeba Ngakfumbe

---

## License

This project is released under the MIT License.
