#include<iostream>
#include<vector>
using namespace std;
vector<int> encodedHamming(string data){
    vector<int> hamming(8,0);
    hamming[3] = data[0] - '0';
    hamming[5] = data[1] - '0';
    hamming[6] = data[2] - '0';
    hamming[7] = data[3] - '0';
    hamming[1] = hamming[3]^hamming[5]^hamming[7];
    hamming[2] = hamming[3]^hamming[6]^hamming[7];
    hamming[4] = hamming[5]^hamming[6]^hamming[7];
    return hamming; 
}
void displayCode(vector<int>& code){
    int n = code.size();
    for(int i=1;i<=7;i++){
        cout<<code[i]<<" ";
    }
    cout<<endl;
    return;
}
void decodeHamming(vector<int>& received){
    int s1 = received[1]^received[3]^received[5]^received[7];
    int s2 = received[2]^received[3]^received[6]^received[7];
    int s4 = received[4]^received[5]^received[6]^received[7];

    int errorPosition = s1 + (s2*2) + (s4*4);
    cout<<"\nSyndrome: "<<s4<<s2<<s1<<endl;
    if(errorPosition == 0){
        cout<<"No error detected."<<endl;
    }
    else{
        cout<<"Error detected at position: "<<errorPosition<<endl;

        received[errorPosition] ^= 1;
        cout<<"Enter corrected successfully"<<endl;
    }
    cout<<"Corrected Hamming codde: ";
    displayCode(received);

    cout<<"Recovered Data: ";
    cout<<received[3]<<received[5]<<received[6]<<received[7]<<endl;
}
int main(){
    string data;
    cout<<"Enter 4-bit binary data: ";
    cin>>data;
    vector<int> encoded = encodedHamming(data);
    cout<<"Orignal Data: "<<data<<endl;
    cout<<"Generated Hamming Code: ";
    displayCode(encoded);
    int position;
    cout<<"Enter error position (0 for no error, 1-7 to flip a bit): ";
    cin>>position;
    if(position < 0 || position > 7){
        cout<<"Invalid error position! \n";
        return 0;
    }
    vector<int> received = encoded;
    if(position != 0){
        received[position] ^= 1;
    }
    cout<<"\nReceived Hamming Code: ";
    displayCode(received);
    decodeHamming(received);
    return 0;
}