#include <iostream>
#include <fstream>
#include <string>
#include <map>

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
    std::map<std::string, int> intentosPorIp;
    while (std::getline(archivo, linea)) {
        if ((linea.find("]: Failed password for ") != std::string::npos) ||                   
            (linea.find("]: Failed keyboard-interactive/pam for ") != std::string::npos)) {   
            
            // Intento fallido de contraseña (password o keyboard-interactive): suma 1

            contador++;
            // Sacar la IP: está entre "from " y el próximo espacio
            size_t pos = linea.find("from ");                                                
            size_t inicio = pos + 5;
            size_t fin = linea.find(" ", inicio);
            int largo = fin - inicio;
            std::string ip = linea.substr(inicio, largo);
            intentosPorIp[ip]++;

        } else if ((linea.find("]: message repeated ") != std::string::npos) &&               
                   (linea.find("[ Failed password for ") != std::string::npos)) {
              
            // rsyslog juntó varios intentos iguales: "message repeated N times"  
            
            // Sacar cuántas veces se repitió el mensaje  
            size_t pos = linea.find("repeated ");
            std::string resto = linea.substr(pos + 9); 
            int n = std::stoi(resto); 
            contador += n;

            // Sacar la IP: está entre "from " y el próximo espacio
            size_t posFrom = linea.find("from ");
            size_t inicio = posFrom + 5;
            size_t fin = linea.find(" ", inicio);
            int largo = fin - inicio;
            std::string ip = linea.substr(inicio, largo);
            intentosPorIp[ip] += n;
        
        } else if ((linea.find("]: PAM ") != std::string::npos) &&                            
                   (linea.find(" more authentication failures") != std::string::npos)) {
                
            // PAM avisa que hubo N fallos más en la misma conexión   

            size_t pos = linea.find("PAM ");
            std::string resto = linea.substr(pos + 4); 
            int n = std::stoi(resto); 
            contador += n;

            // Sacar la IP: está entre "rhost=" y el próximo espacio
            size_t posRhost = linea.find("rhost=");
            size_t inicio = posRhost + 6;
            size_t fin = linea.find(" ", inicio);
            int largo = fin - inicio;
            std::string ip = linea.substr(inicio, largo);
            intentosPorIp[ip] += n;
        }
    }
    
    for (const auto& par : intentosPorIp) {
        std::cout << par.first << ": " << par.second << "\n";
    }

    std::cout << "Intentos Fallidos: " << contador << "\n";
    return 0;

} 