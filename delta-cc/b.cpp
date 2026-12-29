#include <iostream>

void load() {
    freopen("CON", "r", stdin);
    
}
int main(int argc, char* argv[]) {

    std::cout << "Tong so: " << argc << "\n";
    for (int i = 0; i < argc; ++i) {
        std::cout << "argv[" << i << "] = " << argv[i] << "\n";
    }
    int a,b,c,d; std::cin >> a >> b >> c >> d;  
    std::cout<<a<<" "<<b<<" "<<c<<" "<<d<<"\n";
}