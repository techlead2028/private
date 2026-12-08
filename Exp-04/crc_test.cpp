
#include <iostream>
#include <string>
using namespace std;

// CRC modulo-2 division
string crcDivision(string data, string generator) {

    int genLen = generator.length();
    string remainder = data;

    for (int i = 0; i <= (int)data.length() - genLen; i++) {

        if (remainder[i] == '1') {

            for (int j = 0; j < genLen; j++) {

                remainder[i + j] =
                    (remainder[i + j] == generator[j]) ? '0' : '1';
            }
        }
    }

    return remainder.substr(remainder.length() - genLen + 1);
}

// Generate CRC codeword
string generateCRC(string data, string generator) {

    string appendedData = data + string(generator.length() - 1, '0');

    string remainder = crcDivision(appendedData, generator);

    return data + remainder;
}

// Verify received codeword
bool verifyCRC(string receivedData, string generator) {

    string remainder = crcDivision(receivedData, generator);

    cout << "Receiver Remainder: " << remainder << endl;

    return remainder == string(generator.length() - 1, '0');
}

int main() {

    string data;
    string generator = "100000111";

    cout << "Enter binary data: ";
    cin >> data;

    // Validate input
    for (char bit : data) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid binary data!" << endl;
            return 0;
        }
    }

    // Generate CRC
    string codeword = generateCRC(data, generator);

    cout << "\nOriginal Data: " << data << endl;
    cout << "Generated CRC Codeword: " << codeword << endl;

    // Scenario selection
    int choice;

    cout << "\n1. Transmit without error";
    cout << "\n2. Simulate transmission error";
    cout << "\nEnter choice: ";
    cin >> choice;

    string receivedData = codeword;

    if (choice == 2) {

        int position;

        cout << "Enter bit position to corrupt (1 to "
             << receivedData.length() << "): ";

        cin >> position;

        if (position < 1 || position > (int)receivedData.length()) {
            cout << "Invalid position!" << endl;
            return 0;
        }
        // Flip selected bit
        receivedData[position - 1] =
            (receivedData[position - 1] == '0') ? '1' : '0';
    }
    else if (choice != 1) {

        cout << "Invalid choice!" << endl;
        return 0;
    }
    cout << "\nReceived Codeword: " << receivedData << endl;
    // Verify at receiver
    if (verifyCRC(receivedData, generator)) {
        cout << "RESULT: No error detected. Data accepted." << endl;
    }
    else {
        cout << "RESULT: Transmission error detected!" << endl;
        cout << "RESULT: Data rejected. Retransmission required." << endl;
    }
    return 0;
}
