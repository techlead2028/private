#include<iostream>
#include<vector>
using namespace std;
void unipolarNRZ(vector<int>& bits){
    cout<<"Unipolar NRZ Encoding: \n";
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 1){
            cout<<"+V ";
        }
        else{
            cout<<"0V ";
        }
    }
    return;
}
void polarNRZ(vector<int>& bits){
    cout<<"Polar NRZ: \n";
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 1){
            cout<<"+V ";
        }
        else{
            cout<<"-V ";
        }
    }
    return;
} 
void NRZ_L(vector<int>& bits){
    cout<<"NRZ-L Encoding: \n";
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 1){
            cout<<"-V ";
        }
        else{
            cout<<"+V ";
        }
    }
    return ;
}
void NRZ_I(vector<int> & bits){
    cout<<"NRZ-I Encoding: \n";
    string str = "-V ";
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 1){
            if(str == "-V "){
                str = "+V ";
            }
            else{
                str = "-V ";
            }
        }
        cout<<str;
    }
    return ;
}
void Bipolar(vector<int>& bits){
    cout<<"Bipolar Encoding: \n";
    int level = -1;
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 1){
            level = -level;
            if(level == 1){
                cout<<"+V ";
            }
            else{
                cout<<"-V ";
            }
        }
        else{
            cout<<"0V ";
        }
    }
    return;
}
void Manchester(vector<int> & bits){
    cout<<"Manchester Encoding: ";
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 0){
            cout<<"+V -V ";
        }
        else{
            cout<<"-V +V ";
        }
    }
}
void differentialManchester(vector<int>& bits){
    cout<<"Differential Manchester Encoding: ";
    int level = 1;
    for(int i=0;i<bits.size();i++){
        if(bits[i] == 0){
            level = -level;
        }
        if(level == 1){
            cout<<"+V ";
        }
        else{
            cout<<"-V ";
        }
        level = -level;
        if(level == 1){
            cout<<"+V ";
        }
        else{
            cout<<"-V ";
        }

    }
    return;
}
int main(){
    int n;
    cout<<"Enter the number of bits: ";
    cin>>n;
    vector<int> bits;
    cout<<"Enter the bits one by one: ";
    for(int i=0;i<n;i++){
        int q;
        cin>>q;
        if(q != 0 && q != 1){
            cout<<"Invalid Input.";
            return 0;
        }
        bits.push_back(q);
    }
    while(true){
        cout<<"\n1.Unipolar NRZ Encoding\n2.Polar NRZ Encoding\n3.NRZ-L Encoding\n4.NRZ-I Encoding\n5.Bipolar AMI\n6.Manchester Encoding\n7. Differential Manchester Encoding\n8.Exit\n";
        cout<<"Enter your choice: ";
        int choice;
        cin>>choice;
        if(choice == 1){
            unipolarNRZ(bits);
        }
        else if(choice == 2){
            polarNRZ(bits);
        }
        else if(choice == 3){
            NRZ_L(bits);
        }
        else if(choice == 4){
            NRZ_I(bits);
        }
        else if(choice == 5){
            Bipolar(bits);
        }
        else if(choice == 6){
            Manchester(bits);
        }
        else if(choice == 7){
            differentialManchester(bits);
        }
        else if(choice == 8){
            cout<<"Exiting.........";
            return 0;
        }
        else{
            cout<<"Invalid choice.\n";
        }
    }
    
    return 0;
}
