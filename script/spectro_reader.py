# =====================================================
# Spectro Arduino Serial Reader + Auto CSV Export
# Works with Arduino Nano sending tables & CSV lines
# =====================================================

import serial
import time
import csv
import os

# ------------------------------
# CONFIGURATION
# ------------------------------
arduino_port = "COM3"  # Cambia esto al puerto correcto
baud_rate = 115200
csv_file = "spectro_data.csv"

# ------------------------------
# OPEN SERIAL PORT
# ------------------------------
try:
    ser = serial.Serial(arduino_port, baud_rate, timeout=1)
    time.sleep(2)  # Esperar a que Arduino reinicie
    print(f"Connected to {arduino_port} at {baud_rate} baud.")
except:
    print(f"Failed to connect to {arduino_port}. Check the port!")
    exit()

# ------------------------------
# PREPARE CSV FILE
# ------------------------------
if not os.path.exists(csv_file):
    with open(csv_file, 'w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(["Time", "MeasurementID", "Channel", "Wavelength(nm)", "I0", "I", "Absorbance", "Transmittance(%)"])
        print(f"CSV file '{csv_file}' created.")

# ------------------------------
# MAIN LOOP
# ------------------------------
reading = False

print("\nType 'start' to begin reading, 'stop' to stop, 'exit' to quit.\n")

while True:
    cmd = input("Command: ").strip().lower()

    if cmd == "start":
        reading = True
        print("📡 Reading data from Arduino... (Press 'stop' to end)\n")

        while reading:
            if ser.in_waiting:
                line = ser.readline().decode(errors='ignore').rstrip()
                if line:
                    print(line)  # Print the line in CMD

                    # Save CSV lines automatically
                    # Lines starting with digits or time format
                    if line[0].isdigit() or line.startswith("Time"):
                        try:
                            fields = line.split(',')
                            if len(fields) == 8:
                                with open(csv_file, 'a', newline='') as f:
                                    writer = csv.writer(f)
                                    writer.writerow(fields)
                        except:
                            pass

            # Check for user input to stop reading
            if os.name == 'nt':  # Windows
                import msvcrt
                if msvcrt.kbhit():
                    key = msvcrt.getwch()
                    if key.lower() == 's':
                        reading = False
                        print("\n⏹ Reading stopped by user.")
                        break

    elif cmd == "stop":
        reading = False
        print("⏹ Reading stopped manually.")

    elif cmd == "exit":
        print("Exiting program.")
        ser.close()
        break

    else:
        print("Unknown command. Type 'start', 'stop', or 'exit'.")
