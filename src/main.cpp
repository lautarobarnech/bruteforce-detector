#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

const std::map<std::string, int> diasAntesDelMes = {
    {"Jan", 0},   {"Feb", 31},  {"Mar", 59},  {"Apr", 90},
    {"May", 120}, {"Jun", 151}, {"Jul", 181}, {"Aug", 212},
    {"Sep", 243}, {"Oct", 273}, {"Nov", 304}, {"Dec", 334},
};

int segundosDelAnio(const std::string &linea) {

    // Sacar cada parte de "Nov 21 22:02:40"
    std::string mes = linea.substr(0, 3);
    int dia = std::stoi(linea.substr(4, 2));
    int horas = std::stoi(linea.substr(7, 2));
    int minutos = std::stoi(linea.substr(10, 2));
    int segundos = std::stoi(linea.substr(13, 2));

    // (1 de enero = 0, 21 de noviembre = 324)
    int diaDelAnio = diasAntesDelMes.at(mes) + dia - 1;

    return diaDelAnio * 86400 + horas * 3600 + minutos * 60 + segundos;
}

bool contiene(const std::string &linea, 
              const std::string &texto) {
    return linea.find(texto) != std::string::npos;
}

bool empiezaCon(const std::string &mensaje, 
                const std::string &texto) {
    return mensaje.substr(0, texto.size()) == texto;
}

std::string sacarMensaje(const std::string &linea) {
    size_t pos = linea.find("]: ");
    if (pos == std::string::npos) {
        return "";
    }
    return linea.substr(pos + 3);
}

std::string sacarRepetido(const std::string &mensaje) {
    size_t pos = mensaje.find("[ ");
    if (pos == std::string::npos) {
        return "";
    }
    return mensaje.substr(pos + 2);
}

std::string sacarIp(const std::string &linea,
                    const std::string &marca, bool ultima) {
    size_t pos;

    if (ultima) {
        pos = linea.rfind(marca);
    } else {
        pos = linea.find(marca);
    }
    
    if (pos == std::string::npos) {
        return "";
    }

    const size_t inicio = pos + marca.size();
    const size_t fin = linea.find(" ", inicio);
    int largo = fin - inicio;
    
    return linea.substr(inicio, largo);
}

int main(int argc, char *argv[]) {

    if (argc < 2) {
        std::cerr << "Falta el archivo a analizar." << "\n";
        std::cerr << "Uso: ./bruteforce-detector <archivo>" << "\n";
        return 1;
    }

    std::ifstream archivo(argv[1]);
    if (!archivo) {
        std::cerr << "No se pudo abrir " << argv[1] << "\n";
        return 1;
    }

    std::string linea;
    long long contador = 0;
    std::map<std::string, long long> intentosPorIp;
    while (std::getline(archivo, linea)) {
        std::string mensaje = sacarMensaje(linea);
        
        if (empiezaCon(mensaje, "Failed password for ") ||
            empiezaCon(mensaje, "Failed keyboard-interactive/pam for ")) {

            // Sacar la IP: está entre "from " y el próximo espacio
            std::string ip = sacarIp(linea, "from ", true);
            if (ip == "") {
                std::cerr << "Linea sin IP: " << linea << "\n";
            } else {
                // Intento fallido (password o keyboard-interactive): suma 1
                contador++;
                intentosPorIp[ip]++;
            }
            
        } else if (empiezaCon(mensaje, "message repeated ") &&
                   empiezaCon(sacarRepetido(mensaje), "Failed password for ")) {

            // rsyslog juntó varios intentos iguales: "message repeated N times"

            // Sacar cuántas veces se repitió el mensaje
            try {
                std::string resto = mensaje.substr(17);
                size_t usados;
                int n = std::stoi(resto, &usados);

                if (n >= 1 && empiezaCon(resto.substr(usados), " times:")) {
                    std::string ip = sacarIp(linea, "from ", true);
                    if (ip == "") {
                        std::cerr << "Linea sin IP: " << linea << "\n";
                    } else {
                        contador += n;
                        intentosPorIp[ip] += n;
                    }
                } else {
                    std::cerr << "Linea con numero invalido: " << linea << "\n";
                }

            } catch (const std::invalid_argument &e) {
                std::cerr << "Linea rota: " << linea << "\n";

            } catch (const std::out_of_range &e) {
                std::cerr << "Linea con numero invalido: " << linea << "\n";
            }

        } else if (empiezaCon(mensaje, "PAM ") &&
                   contiene(mensaje, " more authentication failures")) {

            // PAM avisa que hubo N fallos más en la misma conexión

            // Sacar cuántos fallos más hubo
            try {
                std::string resto = mensaje.substr(4);
                size_t usados;
                int n = std::stoi(resto, &usados);

                if (n >= 1 && empiezaCon(resto.substr(usados), " more ")) {
                    std::string ip = sacarIp(linea, "rhost=", false);
                    if (ip == "") {
                        std::cerr << "Linea sin IP: " << linea << "\n";
                    } else {
                        contador += n;
                        intentosPorIp[ip] += n;
                    }
                } else {
                    std::cerr << "Linea con numero invalido: " << linea << "\n";
                }

            } catch (const std::invalid_argument &e) {
                std::cerr << "Linea rota: " << linea << "\n";

            } catch (const std::out_of_range &e) {
                std::cerr << "Linea con numero invalido: " << linea << "\n";
            }
        }
    }

    for (const auto &par : intentosPorIp) {
        std::cout << par.first << ": " << par.second << "\n";
    }

    std::cout << "Intentos Fallidos: " << contador << "\n";
    return 0;
}
