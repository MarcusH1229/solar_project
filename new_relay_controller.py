import time
import sqlite3
from pathlib import Path
from gpiozero import DigitalOutputDevice
from datetime import datetime

def main():
    # Anchor path to the script's folder so it always finds file_name.db
    db_path = Path(__file__).parent / "victronData_15.db"
    relay = DigitalOutputDevice(5)

    with sqlite3.connect(db_path) as conn:
        cursor = conn.cursor()
        while True:
            currentTime = datetime.now()
            print("one cycle")
            if currentTime.second == 30 or currentTime.second == 29 or currentTime.second == 31:
                # reading at the :30 mark means it's not reading at the same time the data collector writes (:00)
                cursor.execute("""
                    SELECT timestamp, battVoltage FROM readings ORDER BY rowid DESC LIMIT 1
                """)
                data = cursor.fetchall() # outputs a list of one with the one item being a tuple
                print("\n\ndata fetched!\n\n")
                if data: # the command returns an empty list if there is no data in the file, and an empty list counts as false
                    dataTuple = data[0]
                    voltage = dataTuple[1]
                    timestamp = dataTuple[0]
                    handle_voltage(voltage, relay)
            time.sleep(1)


def handle_voltage(volts, relay):
    if volts > 13.0:
        relay.on()
        print("voltage tested, relay on")
        print(volts)
    elif volts < 12.3:
        relay.off()
        print("voltage tested, relay off")
        print(volts)
    else:
        print("voltage tested, no action")
        print(volts)

if __name__ == "__main__":
    main()
