#include <iostream>
#include <fstream>
#include <string>

int main(int argc, char* argv[]) {

    if (argc < 2 ) {
        std::cout << "Falta el archivo a analizar." << "\n";
        std::cout << "Uso: ./bruteforce-detector <archivo>" << "\n";
        return 1;
    }

    std::ifstream archivo(argv[1]);
    if (!archivo) {
        std::cout << "No se pudo abrir " << argv[1] << "\n";
        return 1;
    }

    std::string linea;
    int contador = 0;
    while (std::getline(archivo, linea)) {
        if ((linea.find("]: Failed password for ") != std::string::npos) ||                   // Intento fallido de contraseña (password o keyboard-interactive): suma 1
            (linea.find("]: Failed keyboard-interactive/pam for ") != std::string::npos)) {   
            
            contador++;
            // Sacar la IP: está entre "from " y el próximo espacio
            size_t pos = linea.find("from ");                                                
            size_t inicio = pos + 5;
            size_t fin = linea.find(" ", inicio);
            int largo = fin - inicio;
            std::string ip = linea.substr(inicio, largo);
            std::cout << ip << "\n";

        } else if ((linea.find("]: message repeated ") != std::string::npos) &&               // rsyslog juntó varios intentos iguales: "message repeated N times"
                   (linea.find("[ Failed password for ") != std::string::npos)) {
                    
            size_t pos = linea.find("repeated ");
            std::string resto = linea.substr(pos + 9); 
            int n = std::stoi(resto); 
            contador += n;
        
        } else if ((linea.find("]: PAM ") != std::string::npos) &&                            // PAM avisa que hubo N fallos más en la misma conexión
                   (linea.find(" more authentication failures") != std::string::npos)) {
                    
            size_t pos = linea.find("PAM ");
            std::string resto = linea.substr(pos + 4); 
            int n = std::stoi(resto); 
            contador += n;
        }
    }
    
    std::cout << "Intentos Fallidos: " << contador << "\n";
    return 0;

} 