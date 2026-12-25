#include <stdio.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <sqlite3.h>
#include <time.h>

#define BAUD B19200 // baud speed of victron

/*
 * The Victron MPPT serial output is in this format: 
*  PID	 0xA04C
* FW	116
* SER#	HQ1803BV4I4
* V	12600
* I	-150
* VPV	15060
* PPV	1
* we care about the V, I, VPV, and PPV lines, which are the battery voltage, battery current, panel voltage, and panel power respectively
*/
typedef enum
{
	LINE_IGNORE, // data given by the victron that is not useful
	LINE_FRAME, // header line
	LINE_VOLTAGE, // voltage line
	LINE_CURRENT, // current line
	LINE_PANEL_VOLTAGE, // panel voltage line
	LINE_PANEL_POWER, // panel power line
} LineKind;

typedef struct
{
	long long timestamp;
	double voltage;
	double current;
	double panelVoltage;
	double panelPower;
} Reading;

void printTime()
{
	time_t theTime;
	time(&theTime);
	printf("\ntime: %s", ctime(&theTime));
}

/*
 * Returns the unix time if it is on a minute multiple of 5 (10:05:00, 10:10:00, 10:15:00, etc.)
 * Otherwise returns 0
*/
long long getTimeStampValue()
{
	long long timeInUnixEpoch; // the value stored in a time_t variable is seconds since the unix epoch in 1970
	time_t theTime;
	struct tm timeStruct;
	
	time(&theTime);
	timeInUnixEpoch = (long long)theTime;
	timeStruct = *localtime(&theTime); // localtime func takes a pointer to a time_t and returns a pointer to a tm struct. 
	
	if(timeStruct.tm_sec == 0 && timeStruct.tm_min % 5 == 0) 
	{
		// do nothing, we are storing this frame so the timestamp remains
	}
	else
	{
		timeInUnixEpoch = 0; // we are not storing this frame so the function returns false
	}
	printf("min: %d, sec: %d\n", timeStruct.tm_min, timeStruct.tm_sec);
	
	return timeInUnixEpoch;
}

float parseCurrent(char arrayOfAmpereValue[])
{
	float ampereValue;
	int q;
	int isNegative;
	if(arrayOfAmpereValue[2] == '-') // is it a negative num
	{
		q = 3;
		isNegative = 1;
	}
	else
	{
		q = 2;
		isNegative = 0;
	}
	ampereValue = arrayOfAmpereValue[q] - '0';
	q++;
	while(arrayOfAmpereValue[q] != '\r') // finds the end of the string
	{
		ampereValue = (ampereValue * 10) + arrayOfAmpereValue[q] - '0';
		// multiplies the current num by 10 and adds the next digit, allows you to build the number left to right
		q++;
	}
	if(isNegative) // makes the number negative if the bool is true
	{
		ampereValue *= -1;
	}
	ampereValue /= 1000; // convert from miliamps to amps
	return ampereValue;
}

double parseVoltage(char arrayOfBattVoltValue[])
{
	double battVoltValue;
	if(arrayOfBattVoltValue[7] == '\r') // checks if its a single or double digit voltage
	{
	// value comes out as V 131234, so we have to use a different method to get the decimal point
	battVoltValue = arrayOfBattVoltValue[2] - '0'; // converts the first digit to a number
	battVoltValue *= 10;
	battVoltValue += arrayOfBattVoltValue[3] - '0';
	battVoltValue += (double)(arrayOfBattVoltValue[4] - '0') / 10;
	battVoltValue += (double)(arrayOfBattVoltValue[5] - '0') / 100;
	}
	else
	{
		// could come out as 91234, so need to use a different method to get the decimal point
		battVoltValue = arrayOfBattVoltValue[2] - '0';
		battVoltValue += (double)(arrayOfBattVoltValue[3] - '0') / 10;
		battVoltValue += (double)(arrayOfBattVoltValue[4] - '0') / 100;
	}
	return battVoltValue;
}

double parsePanelVoltage(char arrayOfPanelVoltageValue[])
{
	double panelVoltageValue;
	if(arrayOfPanelVoltageValue[9] == '\r') // checks if its a single or double digit voltage
	{
		// same logic as battVoltValue
		panelVoltageValue = arrayOfPanelVoltageValue[4] - '0';
		panelVoltageValue *= 10;
		panelVoltageValue += arrayOfPanelVoltageValue[5] - '0';
		panelVoltageValue += (double)(arrayOfPanelVoltageValue[6] - '0') / 10;
		panelVoltageValue += (double)(arrayOfPanelVoltageValue[7] - '0') / 100;
	}
	else
	{
		panelVoltageValue = arrayOfPanelVoltageValue[4] - '0';
		panelVoltageValue += (double)(arrayOfPanelVoltageValue[5] - '0') / 10;
		panelVoltageValue += (double)(arrayOfPanelVoltageValue[6] - '0') / 100;
	}
	return panelVoltageValue;
}
double parsePanelPower(char arrayOfPanelPowerValue[])
{
	double panelPowerValue;
	panelPowerValue = arrayOfPanelPowerValue[4] - '0';
	if(arrayOfPanelPowerValue[5] != '\r')
	{
		panelPowerValue *= 10;
		panelPowerValue += arrayOfPanelPowerValue[5] - '0';
		if(arrayOfPanelPowerValue[6] != '\r')
		{
			panelPowerValue *= 10;
			panelPowerValue += arrayOfPanelPowerValue[6] - '0';
		}
	}
	return panelPowerValue;
}
// Takes a line and and classifies it as a header line, voltage line, or current line
// If it is not a header line, voltage line, or current line, its classified as ignored
LineKind classifyLine(char line[])
{
	if(line[0] == 'I' && line[1] == '\t')
	{
		return LINE_CURRENT;
	}
	else if(line[0] == 'V' && line[1] == '\t')
	{
		return LINE_VOLTAGE;
	}
	else if(line[0] == 'P' && line[1] == 'I')
	{
		return LINE_FRAME;
	}
	else if(line[0] == 'V' && line[1] == 'P' && line[2] == 'V')
	{
		return LINE_PANEL_VOLTAGE;
	}
	else if(line[0] == 'P' && line[1] == 'P' && line[2] == 'V')
	{
		return LINE_PANEL_POWER;
	}
	return LINE_IGNORE;
}

void storeValues(sqlite3 *db, long long timestamp, double batteryVoltage, double batteryAmperes, double panelVoltage, double panelPower)
{
	char sqlInsertCommand[300];
	char *errorMessage;
	snprintf(sqlInsertCommand, sizeof(sqlInsertCommand), "INSERT INTO readings(timestamp, battVoltage, battAmps, panelVoltage, panelPower) VALUES(%lld, %lf, %lf, %lf, %lf);",timestamp, batteryVoltage, batteryAmperes, panelVoltage, panelPower);
	// see practiceSQ.c for notes about this function
	int isDataInserted = sqlite3_exec(db, sqlInsertCommand, NULL, NULL, &errorMessage);
	if(isDataInserted != SQLITE_OK)
	{
		perror("inserting data");
		printTime();
	}
}


/*
 * One finished line comes in. Either it is ignored, or it fills in the next
 * slot of the Reading. Voltage is only accepted while we are waiting for
 * voltage, and current only while we are waiting for current. A line that
 * shows up in the wrong place is skipped instead of being written into the
 * wrong column.
 */
void handleLine(sqlite3 *db, Reading *reading, char line[])
{
	switch(classifyLine(line)) // sends line to be classified
	{
	case LINE_IGNORE: // data given by the victron that is not useful
		return;

	case LINE_FRAME: // this is a header line, so we take the timestamp
		printTime();
		reading->timestamp = getTimeStampValue(); // timestamp value is 0 if it is not a frame that we want to store
		printf("timestamp: %lld", reading->timestamp);
		break;

	case LINE_VOLTAGE: // this is a voltage line, so we take the voltage and store it
		reading->voltage = parseVoltage(line);
		printf("\nbattery voltage: %lf", reading->voltage);
		break;

	case LINE_CURRENT: // this is a current line, so we take the current and store it
		reading->current = parseCurrent(line);
		printf("\namperes: %lf", reading->current);
		break;
	case LINE_PANEL_VOLTAGE: // this is a panel voltage line, so we take the voltage and store it
		reading->panelVoltage = parsePanelVoltage(line);
		printf("\npanel voltage: %lf", reading->panelVoltage);
		break;
	case LINE_PANEL_POWER: // this is a panel power line, so we take the power and store it
		reading->panelPower = parsePanelPower(line);
		printf("\npanel power: %lf\n\n\n", reading->panelPower);
		if(reading->timestamp) // timestamp is 0 if it is not a frame that we want to store
		{	
			storeValues(db, reading->timestamp, reading->voltage, reading->current, reading->panelVoltage, reading->panelPower); // when we get the final value we need, we store it in the database
			printf("\n^^^^^FRAME STORED!^^^^^\n\n\n");
		}
		break;
	}
}

/*
 * Read one serial line into buffer, stopping at '\n' (the '\n' itself is not stored).
 * The line still ends with '\r', which parseCurrent looks for.
 * Returns how many characters were stored, or -1 if read() fails.
 * A return of 0 is a blank line. The caller skips those and keeps going.
 */
int readLine(int victron, char buffer[], int bufferSize)
{
	int i = 0;

	while(i < bufferSize - 1)
	{
		char byteFromVictron;
		int isReadSuccessful = read(victron, &byteFromVictron, 1);
		if(isReadSuccessful <= 0)
		{
			return -1;
		}
		if(byteFromVictron == '\n')
		{
			buffer[i] = '\0';
			return i;
		}
		buffer[i] = byteFromVictron;
		i++;
	}

	/* Line was longer than the buffer. Keep what fits so we don't write past the end. */
	buffer[i] = '\0';
	return i;
}

int main()
{
	// creating sql file
	sqlite3 *dataBase;
	int isDBOpened = sqlite3_open("victronData_15.db", &dataBase);
	if(isDBOpened != SQLITE_OK)
	{
		perror("opening database");
		sqlite3_close(dataBase);
		return 1;
	}

	// creating sql table
	const char *createTableSQL = "CREATE TABLE IF NOT EXISTS readings(""battVoltage REAL,""battAmps REAL,""timestamp REAL,""panelVoltage REAL,""panelPower REAL);"; // sql command is just a string
	char *errorMessage;
	int isTableOpened = sqlite3_exec(dataBase, createTableSQL, NULL, NULL, &errorMessage); // the first null would be selecting a part of the database, the second null would be where to pass the data

	if(isTableOpened != SQLITE_OK)
	{
		perror("opening table");
		sqlite3_close(dataBase);
		return 1;
	}

	// opening victron serial
	int victron = open("/dev/ttyUSB0", O_RDONLY | O_NOCTTY);
	if(victron < 0)
	{
		perror("opening serial");
		return 1;
	}

	struct termios victronSettings; // see serials.c for more info on how/why the victron setup works
	tcgetattr(victron, &victronSettings);
	cfsetispeed(&victronSettings, BAUD);
	cfsetospeed(&victronSettings, BAUD);

	// configuring 8N1: 8 bits transmitted at a time, no parity, 1 stop bit
	victronSettings.c_cflag = victronSettings.c_cflag & ~PARENB; // this turns off parity: "keep the c_cflag variable the same, just remove the parity bit"
	victronSettings.c_cflag = victronSettings.c_cflag & ~CSTOPB; // turns off second stop bit, now we just have one stop bit
	victronSettings.c_cflag |= CS8; // 8 bits transmitted at a time
	victronSettings.c_cflag |= CREAD | CLOCAL; // CREAD: read the data, CLOCAL: local line, don't change port settings

	victronSettings.c_lflag = 0;
	victronSettings.c_iflag = 0;
	victronSettings.c_oflag = 0;

	victronSettings.c_cc[VMIN] = 1;
	victronSettings.c_cc[VTIME] = 0;

	tcsetattr(victron, TCSANOW, &victronSettings);

	char buffer[77];
	Reading reading = {0}; // just starts all the values at 0. 

	while(1)
	{
		int lineLength = readLine(victron, buffer, (int)sizeof buffer);
		if(lineLength < 0)
		{
			perror("reading serial");
			break;
		}
		if(lineLength == 0)
		{
			continue; // blank line
		}
		handleLine(dataBase, &reading, buffer); // sends line to be classified
	}

	sqlite3_close(dataBase);
	close(victron);
	return 0;
}
