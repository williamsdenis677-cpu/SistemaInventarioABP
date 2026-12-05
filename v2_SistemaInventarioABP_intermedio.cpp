#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <cmath>
#include <thread>
#include <chrono>
#include <conio.h>
#include <ctime>
#include <algorithm>
#include <locale>
#include <stack>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

using namespace std;

#define RESET         "\033[0m"
#define NEGRITA       "\033[1m"
#define ATENUADO      "\033[2m"
#define ROJO          "\033[31m"
#define VERDE         "\033[32m"
#define AMARILLO      "\033[33m"
#define AZUL          "\033[34m"
#define CIAN          "\033[36m"
#define BLANCO        "\033[37m"
#define FONDO_AZUL    "\033[44m"

struct Articulo {
    int cod;
    string nom;
    string cat;
    int cant;
    double precio;
    string sucursal;
    string proveedor;
    string pasilloRack;

    Articulo()
        : cod(0), nom(""), cat(""), cant(0), precio(0.0),
        sucursal("San Pedro Sula"), proveedor("UTH Proveedores"), pasilloRack("Pasillo A-1") {
    }
};

struct NodoBST {
    Articulo dato;
    NodoBST* izquierda;
    NodoBST* derecha;

    NodoBST(Articulo art) : dato(art), izquierda(nullptr), derecha(nullptr) {}
};

stack<string> pilaHistorialMovimientos;

void habilitarANSIWindows() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

void limpiarPantalla() {
    cout << "\033[2J\033[H" << flush;
}

void inicializarConsolaVentana() {
#ifdef _WIN32
    habilitarANSIWindows();
    system("chcp 65001 > nul");
    system("title Inventario UTH v2.0");
    system("mode con cols=140 lines=46");
    HWND hwnd = GetConsoleWindow();
    if (hwnd != nullptr) {
        ShowWindow(hwnd, SW_MAXIMIZE);
    }
    habilitarANSIWindows();
#endif
}

void reproducirSonido(int tipo) {
#ifdef _WIN32
    if (tipo == 1) { Beep(1100, 70); Beep(1500, 90); }
    else if (tipo == 2) { Beep(400, 180); }
    else if (tipo == 3) { Beep(750, 20); }
#endif
}

void limpiarEntrada() {
    cin.clear();
    cin.ignore(32767, '\n');
}

void pausar() {
    cout << "\n  " << ATENUADO << "Presione [Enter] para volver al menu..." << RESET << flush;
    cin.get();
}

string leerClaveOculta() {
    string clave = "";
    while (true) {
        int ch = _getch();
        if (ch == 13) {
            cout << "\n" << flush;
            break;
        }
        else if (ch == 8) {
            if (!clave.empty()) {
                clave.pop_back();
                cout << "\b \b" << flush;
            }
        }
        else if (ch >= 32 && ch <= 126) {
            clave.push_back((char)ch);
            cout << "*" << flush;
        }
    }
    return clave;
}

string obtenerTimestampActual() {
    time_t ahora = time(0);
    char buffer[80];
    tm tiempoLocal;
#ifdef _WIN32
    localtime_s(&tiempoLocal, &ahora);
#else
    tiempoLocal = *localtime(&ahora);
#endif
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &tiempoLocal);
    return string(buffer);
}

void registrarLog(const string& accion, const string& operador = "gerente") {
    string registro = "[" + obtenerTimestampActual() + "] " + accion;
    pilaHistorialMovimientos.push(registro);

    ofstream log("sistema_auditoria.log", ios::app);
    if (log.is_open()) {
        log << "[" << operador << "] - " << registro << "\n";
        log.close();
    }
}

string cifrarDescifrarXOR(string texto) {
    char clave = 'U';
    string resultado = texto;
    for (size_t i = 0; i < texto.size(); i++) {
        resultado[i] = texto[i] ^ clave;
    }
    return resultado;
}

NodoBST* insertarBST(NodoBST* raiz, Articulo art) {
    if (raiz == nullptr) return new NodoBST(art);
    if (art.cod < raiz->dato.cod) raiz->izquierda = insertarBST(raiz->izquierda, art);
    else if (art.cod > raiz->dato.cod) raiz->derecha = insertarBST(raiz->derecha, art);
    return raiz;
}

NodoBST* buscarEnBST(NodoBST* raiz, int codBuscado) {
    if (raiz == nullptr || raiz->dato.cod == codBuscado) return raiz;
    if (codBuscado < raiz->dato.cod) return buscarEnBST(raiz->izquierda, codBuscado);
    return buscarEnBST(raiz->derecha, codBuscado);
}

void liberarBST(NodoBST*& raiz) {
    if (raiz == nullptr) return;
    liberarBST(raiz->izquierda);
    liberarBST(raiz->derecha);
    delete raiz;
    raiz = nullptr;
}

void reconstruirBST(NodoBST*& raiz, const vector<Articulo>& bodega) {
    liberarBST(raiz);
    for (const auto& art : bodega) {
        raiz = insertarBST(raiz, art);
    }
}

bool pantallaLogin(string& operadorActivo) {
    string usuario, clave;
    int intentos = 3;

    while (intentos > 0) {
        limpiarPantalla();
        cout << "\n\n" << CIAN << NEGRITA << "  === LOGIN INVENTARIO UTH (V2) ===\n" << RESET;
        cout << "  Usuario : " << VERDE << "gerente" << RESET << " | Clave : " << AMARILLO << "UTH" << RESET << "\n\n";

        cout << "  1. Usuario: ";
        cin >> usuario;
        limpiarEntrada();

        cout << "  2. Clave  : ";
        clave = leerClaveOculta();

        if (usuario == "gerente" && clave == "UTH") {
            int tokenNumero = 100000 + (rand() % 900000);
            string tokenEsperado = "UTH-" + to_string(tokenNumero);
            string tokenIngresado;

            cout << "\n  Token generado: " << CIAN << NEGRITA << tokenEsperado << RESET << "\n";
            cout << "  Ingrese el token: ";
            getline(cin, tokenIngresado);

            if (tokenIngresado == tokenEsperado || tokenIngresado == to_string(tokenNumero)) {
                operadorActivo = usuario;
                registrarLog("LOGIN_EXITOSO - " + tokenEsperado, operadorActivo);
                return true;
            }
            intentos--;
            cout << ROJO << "  Token incorrecto. Intentos restantes: " << intentos << RESET << "\n";
            this_thread::sleep_for(chrono::milliseconds(900));
        }
        else {
            intentos--;
            cout << ROJO << "  Credenciales incorrectas. Intentos restantes: " << intentos << RESET << "\n";
            this_thread::sleep_for(chrono::milliseconds(900));
        }
    }
    return false;
}

void guardarArchivo(const vector<Articulo>& bodega) {
    ofstream archivo("inventario_core.dat");
    if (!archivo.is_open()) return;
    archivo.imbue(locale("C"));

    archivo << cifrarDescifrarXOR(to_string(bodega.size())) << "\n";
    for (const auto& a : bodega) {
        archivo << cifrarDescifrarXOR(to_string(a.cod)) << "\n";
        archivo << cifrarDescifrarXOR(a.nom) << "\n";
        archivo << cifrarDescifrarXOR(a.cat) << "\n";
        archivo << cifrarDescifrarXOR(to_string(a.cant)) << "\n";
        archivo << cifrarDescifrarXOR(to_string(a.precio)) << "\n";
        archivo << cifrarDescifrarXOR(a.sucursal) << "\n";
        archivo << cifrarDescifrarXOR(a.proveedor) << "\n";
        archivo << cifrarDescifrarXOR(a.pasilloRack) << "\n";
    }
    archivo.close();
}

void cargarArchivo(vector<Articulo>& bodega, NodoBST*& raizBST) {
    ifstream archivo("inventario_core.dat");
    if (!archivo.is_open()) return;
    archivo.imbue(locale("C"));

    string linea;
    if (!getline(archivo, linea) || linea.empty()) return;
    int total = stoi(cifrarDescifrarXOR(linea));
    vector<Articulo> temp;
    for (int i = 0; i < total; i++) {
        Articulo aux;
        if (!getline(archivo, linea)) break; aux.cod = stoi(cifrarDescifrarXOR(linea));
        if (!getline(archivo, linea)) break; aux.nom = cifrarDescifrarXOR(linea);
        if (!getline(archivo, linea)) break; aux.cat = cifrarDescifrarXOR(linea);
        if (!getline(archivo, linea)) break; aux.cant = stoi(cifrarDescifrarXOR(linea));
        if (!getline(archivo, linea)) break; aux.precio = stod(cifrarDescifrarXOR(linea));
        if (!getline(archivo, linea)) break; aux.sucursal = cifrarDescifrarXOR(linea);
        if (!getline(archivo, linea)) break; aux.proveedor = cifrarDescifrarXOR(linea);
        if (!getline(archivo, linea)) break; aux.pasilloRack = cifrarDescifrarXOR(linea);
        temp.push_back(aux);
    }
    bodega = move(temp);
    reconstruirBST(raizBST, bodega);
    archivo.close();
}

int main() {
    srand((unsigned int)time(0));
    inicializarConsolaVentana();

    string operadorActivo = "gerente";
    if (!pantallaLogin(operadorActivo)) return 0;

    vector<Articulo> bodega;
    NodoBST* raizBST = nullptr;
    cargarArchivo(bodega, raizBST);

    int opc = 0;
    do {
        limpiarPantalla();
        cout << CIAN << NEGRITA << "=== MENU INVENTARIO UTH (V2) ===\n" << RESET;
        cout << "1. Registrar producto\n";
        cout << "2. Ver productos\n";
        cout << "3. Cargar 5,000 productos de prueba y buscar en BST\n";
        cout << "4. Ver historial (Pila LIFO)\n";
        cout << "5. Guardar y salir\n";
        cout << "Opcion: ";

        if (!(cin >> opc)) {
            limpiarEntrada();
            continue;
        }
        limpiarEntrada();

        if (opc == 1) {
            Articulo nuevo;
            cout << "Codigo: ";
            cin >> nuevo.cod;
            limpiarEntrada();
            if (buscarEnBST(raizBST, nuevo.cod) != nullptr) {
                cout << ROJO << "Codigo duplicado.\n" << RESET;
                pausar();
                continue;
            }
            cout << "Nombre: "; getline(cin, nuevo.nom);
            cout << "Categoria: "; getline(cin, nuevo.cat);
            cout << "Proveedor: "; getline(cin, nuevo.proveedor);
            cout << "Cantidad: "; cin >> nuevo.cant; limpiarEntrada();
            cout << "Precio: "; cin >> nuevo.precio; limpiarEntrada();

            bodega.push_back(nuevo);
            raizBST = insertarBST(raizBST, nuevo);
            guardarArchivo(bodega);
            registrarLog("REGISTRO_V2 - Cod: " + to_string(nuevo.cod), operadorActivo);
            pausar();
        }
        else if (opc == 2) {
            for (const auto& a : bodega) {
                cout << "Cod: " << a.cod << " | " << a.nom << " | Stock: " << a.cant << " | $" << a.precio << "\n";
            }
            pausar();
        }
        else if (opc == 3) {
            for (int i = 0; i < 5000; i++) {
                Articulo dummy;
                dummy.cod = 10000 + i;
                dummy.nom = "Producto Prueba #" + to_string(i + 1);
                dummy.cat = "Pruebas";
                dummy.cant = (i % 20) + 1;
                dummy.precio = 10.0;
                bodega.push_back(dummy);
            }
            reconstruirBST(raizBST, bodega);
            int codBuscar;
            cout << "Codigo a buscar en BST (ej. 14999): ";
            cin >> codBuscar; limpiarEntrada();
            NodoBST* hallado = buscarEnBST(raizBST, codBuscar);
            if (hallado != nullptr) cout << VERDE << "Encontrado: " << hallado->dato.nom << RESET << "\n";
            else cout << ROJO << "No encontrado.\n" << RESET;
            pausar();
        }
        else if (opc == 4) {
            stack<string> copia = pilaHistorialMovimientos;
            while (!copia.empty()) {
                cout << "- " << copia.top() << "\n";
                copia.pop();
            }
            pausar();
        }
        else if (opc == 5) {
            guardarArchivo(bodega);
            liberarBST(raizBST);
            registrarLog("CIERRE_V2", operadorActivo);
        }
    } while (opc != 5);

    return 0;
}
