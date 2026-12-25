import sqlite3
from pathlib import Path
import matplotlib.pyplot as plt
from datetime import datetime
from zoneinfo import ZoneInfo

def main():
    # Anchor path to the script's folder so it always finds file_name.db
    db_path = Path(__file__).parent / "victronData_15.db"

    with sqlite3.connect(db_path) as conn:
        cursor = conn.cursor()
        # Explicitly select columns in the exact order you want to unpack them
        cursor.execute("""
            SELECT timestamp, battVoltage, battAmps, panelVoltage, panelPower 
            FROM readings
        """)
        rows = cursor.fetchall()
        
    # Unpack rows into separate lists (handles the case where the table is empty)
    if rows:
        timestamps, batt_voltages, batt_amps, panel_voltages, panel_powers = map(list, zip(*rows))
    else:
        timestamps, batt_voltages, batt_amps, panel_voltages, panel_powers = [], [], [], [], []
    
    easternTZ = ZoneInfo("America/New_York") # unix time is in utc so we need to switch to EST
    
    datetimes = [datetime.fromtimestamp(timestamp, tz=easternTZ) for timestamp in timestamps]

    panel_currents = get_panel_current(panel_voltages, panel_powers)
    plot_mpp(datetimes, panel_voltages, panel_currents)
    plot_power_time(datetimes, panel_powers)
    plot_batt_voltage_time(datetimes, batt_voltages)


def get_panel_current(panel_voltage, panel_power):
    panel_current = [0] * len(panel_voltage)
    
    for i in range(len(panel_voltage)):
        panel_current[i] = panel_power[i] / panel_voltage[i]
    
    return panel_current

def plot_mpp(timestamps, panel_voltages, panel_currents):
    
    hours = [time.hour for time in timestamps] # this assumes the data is over the course of one day
    minutes = [time.minute for time in timestamps]
    times = [hour + minute / 60 for hour, minute in zip(hours, minutes)]
    
    figureOne = plt.figure()
    ax1 = figureOne.add_subplot(1, 1, 1)
    ax1.scatter(panel_voltages, panel_currents)
    ax1.set_xlabel('Panel Voltage (V)')
    ax1.set_ylabel('Panel Current (A)')
    ax1.set_title('Max Power Points')
    figureOne.savefig('i_v_curve.png')
    
    figureTwo = plt.figure()
    ax2 = figureTwo.add_subplot(projection='3d')
    ax2.scatter(times, panel_voltages, panel_currents)
    ax2.set_xlabel('Hour')
    ax2.set_xticks([8, 12, 16])
    ax2.set_ylabel('Panel Voltage (V)')
    ax2.set_zlabel('Panel Current (A)')
    ax2.set_title('Max Power Points over Time')
    figureTwo.savefig('max_power_points_over_time.png')

def plot_power_time(timestamps, panel_powers):
    hours = [time.hour for time in timestamps] # this assumes the data is over the course of one day
    minutes = [time.minute for time in timestamps]
    times = [hour + minute / 60 for hour, minute in zip(hours, minutes)]
    
    figureThree = plt.figure()
    ax3 = figureThree.add_subplot(1, 1, 1)
    ax3.scatter(times, panel_powers)
    ax3.set_xlabel('Hour')
    ax3.set_xticks([8, 12, 16])
    ax3.set_ylabel('Panel Power (W)')
    ax3.set_title('Panel Power over Time')
    figureThree.savefig('panel_power_over_time.png')

def plot_batt_voltage_time(timestamps, batt_voltages):
    hours = [time.hour for time in timestamps] # this assumes the data is over the course of one day
    minutes = [time.minute for time in timestamps]
    times = [hour + minute / 60 for hour, minute in zip(hours, minutes)]
    
    figureFour = plt.figure()
    ax4 = figureFour.add_subplot(1, 1, 1)
    ax4.scatter(times, batt_voltages)
    ax4.set_xlabel('Hour')
    ax4.set_xticks([8, 12, 16])
    ax4.set_ylabel('Battery Voltage (V)')
    ax4.set_title('Battery Voltage over Time')
    figureFour.savefig('battery_voltage_over_time.png')

if __name__ == "__main__":
    main()
