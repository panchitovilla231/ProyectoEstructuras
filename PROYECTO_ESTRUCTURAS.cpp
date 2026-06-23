/*
   GENERADOR Y APLICADOR DE EXAMENES
            STUCTURA DE DATOS


   Los reactivos se manejan con una "LISTA DOBLEMENTE ENLAZADA"
   tanto para generar asi como modificar examenes y tambien aplicarlos

   (se navega con flechas izquierda y derecha).


 */

 ///////////////librerias

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <iomanip>
#include <cstdlib>


#ifdef _WIN32
    #include <conio.h>
    #include <windows.h>
    #include <direct.h>
#else
    #include <termios.h>
    #include <unistd.h>
    #include <dirent.h>
    #include <sys/stat.h>
#endif

using namespace std;

const string CARPETA_EXAMENES = "Examenes";

/* ======================== ================================
        STRUCTURAS
  ============================================================ */

// Un reactivo = una pregunta de examen. Es un nodo de lista doble.
struct Reactivo {
    string pregunta;
    string opciones[4];
    string respuestaCorrecta;   // "op1", "op2", "op3" u "op4"
    float  puntos = 0;
    string respuestaUsuario;    // se llena solo al aplicar el examen
    Reactivo* anterior = nullptr;
    Reactivo* siguiente = nullptr;
};

// Lista doblemente enlazada de reactivos.
struct ListaReactivos {
    Reactivo* cabeza = nullptr;
    Reactivo* cola   = nullptr;
    Reactivo* actual = nullptr; // nodo (con el que se esta trabajando. )
    int total = 0;
};



const int TECLA_IZQUIERDA = -1;
const int TECLA_DERECHA   = -2;

#ifndef _WIN32

// Implementacion de getch() para Linux/Mac usando termios.
// Si la entrada no es una terminal real (por ejemplo al hacer pruebas
// automatizadas con un pipe), simplemente usamos getchar().

int getch() {
    if (!isatty(STDIN_FILENO)) {
        return getchar();
    }
    struct termios oldt, newt;
    int ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}
#endif

// Lee una tecla y normaliza las flechas izquierda/derecha sin
// importar si se compila en Windows o en Linux/Mac.

int leerTecla() {
    int c = getch();
#ifdef _WIN32
    if (c == 224 || c == 0) {
        int c2 = getch();
        if (c2 == 75) return TECLA_IZQUIERDA; // flecha izquierda
        if (c2 == 77) return TECLA_DERECHA;   // flecha derecha
        return c2;
    }
    return c;
#else
    if (c == 27) { // ESC -> posible secuencia de flecha (ESC [ C/D)
        int c2 = getch();
        if (c2 == '[') {
            int c3 = getch();
            if (c3 == 'C') return TECLA_DERECHA;
            if (c3 == 'D') return TECLA_IZQUIERDA;
            return c3;
        }
        return 27;
    }
    return c;
#endif
}

void limpiarPantalla() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausa() {
    cout << "\nPresiona ENTER para continuar...";
    cin.get();
}

/* ============================ ===========================
    LECTURA DE DATOS DESDE TECLADO (con validacion)
 * ============================================================ */

int leerEntero(const string &mensaje) {
    int valor;
    while (true) {
        cout << mensaje;
        if (cin >> valor) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return valor;
        }
        cout << "Entrada invalida, debes escribir un numero entero.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

float leerFlotante(const string &mensaje) {
    float valor;
    while (true) {
        cout << mensaje;
        if (cin >> valor) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return valor;
        }
        cout << "Entrada invalida, debes escribir un numero.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string leerLinea(const string &mensaje) {
    string valor;
    cout << mensaje;
    getline(cin, valor);
    return valor;
}

string leerOpcionRespuesta(const string &mensaje) {
    string valor;
    while (true) {
        valor = leerLinea(mensaje);
        if (valor == "op1" || valor == "op2" || valor == "op3" || valor == "op4")
            return valor;
        cout << "Opcion invalida. Escribe op1, op2, op3 u op4.\n";
    }
}

/* ================================== ======================
   OPERACIONES DE LA LISTA DOBLEMENTE ENLAZADA
                                                        **(Memoria dinamica)**
 ============================================================ */

// Inserta un nodo ya creado (con new) al final de la lista.
void insertarFinal(ListaReactivos &lista, Reactivo* nuevo) {
    nuevo->anterior = lista.cola;
    nuevo->siguiente = nullptr;
    if (lista.cola != nullptr) lista.cola->siguiente = nuevo;
    else lista.cabeza = nuevo;
    lista.cola = nuevo;
    if (lista.actual == nullptr) lista.actual = nuevo;
    lista.total++;
}

bool avanzar(ListaReactivos &lista) {
    if (lista.actual != nullptr && lista.actual->siguiente != nullptr) {
        lista.actual = lista.actual->siguiente;
        return true;
    }
    return false;
}

bool retroceder(ListaReactivos &lista) {
    if (lista.actual != nullptr && lista.actual->anterior != nullptr) {
        lista.actual = lista.actual->anterior;
        return true;
    }
    return false;
}

// Elimina el nodo actual liberando su memoria con delete.
void eliminarActual(ListaReactivos &lista) {
    if (lista.actual == nullptr) return;
    Reactivo* nodo = lista.actual;
    Reactivo* prev = nodo->anterior;
    Reactivo* sig  = nodo->siguiente;

    if (prev != nullptr) prev->siguiente = sig; else lista.cabeza = sig;
    if (sig  != nullptr) sig->anterior   = prev; else lista.cola   = prev;

    lista.actual = (sig != nullptr) ? sig : prev;
    delete nodo;
    lista.total--;
}

// Libera toda la memoria dinamica reservada por la lista.
void liberarLista(ListaReactivos &lista) {
    Reactivo* nodo = lista.cabeza;
    while (nodo != nullptr) {
        Reactivo* siguienteNodo = nodo->siguiente;
        delete nodo;
        nodo = siguienteNodo;
    }
    lista.cabeza = lista.cola = lista.actual = nullptr;
    lista.total = 0;
}

int obtenerPosicionActual(ListaReactivos &lista) {
    int pos = 1;
    Reactivo* nodo = lista.cabeza;
    while (nodo != nullptr && nodo != lista.actual) {
        pos++;
        nodo = nodo->siguiente;
    }
    return pos;
}

/* ================================ ============================
   MANEJO DE ARCHIVOS cargar y guardar examenes
  ========================================================= */

string formatoPuntos(float puntos) {
    ostringstream oss;
    if (puntos == static_cast<int>(puntos)) {
        oss << static_cast<int>(puntos);
    } else {
        oss << fixed << setprecision(2) << puntos;
    }
    return oss.str();
}

// Lee un archivo .txt con el formato definido y construye la lista
// doblemente enlazada reservando memoria dinamica para cada reactivo.
bool cargarExamen(const string &rutaArchivo, ListaReactivos &lista) {
    ifstream archivo(rutaArchivo);
    if (!archivo.is_open()) return false;

    liberarLista(lista); // por si la lista ya tenia contenido de datos

    string linea;
    Reactivo* nodoActual = nullptr;

    while (getline(archivo, linea)) {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back(); // CRLF
        if (linea.empty()) continue;

        if (linea.rfind(":p;", 0) == 0) {
            nodoActual = new Reactivo();
            nodoActual->pregunta = linea.substr(3);
        } else if (linea.rfind(":op1;", 0) == 0 && nodoActual) {
            nodoActual->opciones[0] = linea.substr(5);
        } else if (linea.rfind(":op2;", 0) == 0 && nodoActual) {
            nodoActual->opciones[1] = linea.substr(5);
        } else if (linea.rfind(":op3;", 0) == 0 && nodoActual) {
            nodoActual->opciones[2] = linea.substr(5);
        } else if (linea.rfind(":op4;", 0) == 0 && nodoActual) {
            nodoActual->opciones[3] = linea.substr(5);
        } else if (linea.rfind(":r;", 0) == 0 && nodoActual) {
            nodoActual->respuestaCorrecta = linea.substr(3);
        } else if (linea.back() == '.' && nodoActual) {
            string numero = linea.substr(0, linea.size() - 1);
            try {
                nodoActual->puntos = stof(numero);
            } catch (...) {
                nodoActual->puntos = 0;
            }
            insertarFinal(lista, nodoActual);
            nodoActual = nullptr;
        }
    }

    if (nodoActual != nullptr) delete nodoActual; // reactivo incompleto al final
    archivo.close();
    lista.actual = lista.cabeza;
    return true;
}

// Escribe la lista completa al archivo respetando el formato pedido.
bool guardarExamen(const string &rutaArchivo, ListaReactivos &lista) {
    ofstream archivo(rutaArchivo);
    if (!archivo.is_open()) return false;

    Reactivo* nodo = lista.cabeza;
    while (nodo != nullptr) {
        archivo << ":p;"   << nodo->pregunta       << "\n";
        archivo << ":op1;" << nodo->opciones[0]     << "\n";
        archivo << ":op2;" << nodo->opciones[1]     << "\n";
        archivo << ":op3;" << nodo->opciones[2]     << "\n";
        archivo << ":op4;" << nodo->opciones[3]     << "\n";
        archivo << ":r;"   << nodo->respuestaCorrecta << "\n";
        archivo << formatoPuntos(nodo->puntos)      << ".\n";
        nodo = nodo->siguiente;
    }
    archivo.close();
    return true;
}

/* ======================= ===============================
 *  UTILIDADES DE ARCHIVOS ////     CARPETA DE EXAMENES
 * ======================================================== */

void asegurarCarpetaExamenes() {
#ifdef _WIN32
    _mkdir(CARPETA_EXAMENES.c_str());
#else
    mkdir(CARPETA_EXAMENES.c_str(), 0777);
#endif
}

vector<string> listarExamenes() {
    vector<string> archivos;
    asegurarCarpetaExamenes();

#ifdef _WIN32
    WIN32_FIND_DATAA datoArchivo;
    string patron = CARPETA_EXAMENES + "\\*.txt";
    HANDLE hBuscar = FindFirstFileA(patron.c_str(), &datoArchivo);
    if (hBuscar != INVALID_HANDLE_VALUE) {
        do {
            archivos.push_back(datoArchivo.cFileName);
        } while (FindNextFileA(hBuscar, &datoArchivo));
        FindClose(hBuscar);
    }
#else
    DIR* directorio = opendir(CARPETA_EXAMENES.c_str());
    if (directorio != nullptr) {
        struct dirent* entrada;
        while ((entrada = readdir(directorio)) != nullptr) {
            string nombre = entrada->d_name;
            if (nombre.size() > 4 && nombre.substr(nombre.size() - 4) == ".txt") {
                archivos.push_back(nombre);
            }
        }
        closedir(directorio);
    }
#endif

    sort(archivos.begin(), archivos.end());
    return archivos;
}

// Muestra la lista de examenes disponibles y regresa la ruta elegida
// (cadena vacia si no hay examenes o si la opcion es invalida).
string seleccionarExamen() {
    vector<string> archivos = listarExamenes();
    if (archivos.empty()) {
        cout << "No hay examenes disponibles en la carpeta '" << CARPETA_EXAMENES << "'.\n";
        return "";
    }
    cout << "\nExamenes disponibles:\n";
    for (size_t i = 0; i < archivos.size(); i++) {
        cout << "  " << (i + 1) << ". " << archivos[i] << "\n";
    }
    int opcion = leerEntero("Selecciona el numero del examen: ");
    if (opcion < 1 || opcion > static_cast<int>(archivos.size())) {
        cout << "Opcion invalida.\n";
        return "";
    }
    return CARPETA_EXAMENES + "/" + archivos[opcion - 1];
}

/* ================================== ====================
   EDITOR DE REACTIVOS (usado por Generar y Modificar examen)
  ============================================================ */

Reactivo* capturarReactivo() {
    Reactivo* nuevo = new Reactivo(); // Memoria dinamica
    nuevo->pregunta     = leerLinea("Escribe la pregunta: ");
    nuevo->opciones[0]  = leerLinea("Opcion 1: ");
    nuevo->opciones[1]  = leerLinea("Opcion 2: ");
    nuevo->opciones[2]  = leerLinea("Opcion 3: ");
    nuevo->opciones[3]  = leerLinea("Opcion 4: ");
    nuevo->respuestaCorrecta = leerOpcionRespuesta("Cual es la opcion correcta (op1, op2, op3, op4): ");
    nuevo->puntos       = leerFlotante("Puntos asignados a la pregunta: ");
    return nuevo;
}

void mostrarReactivo(Reactivo* nodo, int numero, int total) {
    cout << "\n--- Reactivo " << numero << " de " << total << " ---\n";
    cout << "Pregunta: " << nodo->pregunta << "\n";
    cout << "  1) " << nodo->opciones[0] << "\n";
    cout << "  2) " << nodo->opciones[1] << "\n";
    cout << "  3) " << nodo->opciones[2] << "\n";
    cout << "  4) " << nodo->opciones[3] << "\n";
    cout << "Respuesta correcta : " << nodo->respuestaCorrecta << "\n";
    cout << "Puntos              : " << formatoPuntos(nodo->puntos) << "\n";
}

// Editor interactivo: permite agregar, editar, eliminar y desplazarse
// (anterior/siguiente) entre los reactivos de la lista doblemente enlazada.
void editorDeReactivos(ListaReactivos &lista) {
    int opcion;
    do {
        limpiarPantalla();
        cout << "===== EDITOR DE REACTIVOS =====\n";
        cout << "Total de reactivos: " << lista.total << "\n";
        if (lista.actual != nullptr) {
            mostrarReactivo(lista.actual, obtenerPosicionActual(lista), lista.total);
        } else {
            cout << "(Todavia no hay reactivos)\n";
        }
        cout << "\n1. Agregar nuevo reactivo\n";
        cout << "2. Editar reactivo actual\n";
        cout << "3. Eliminar reactivo actual\n";
        cout << "4. Ir al reactivo siguiente\n";
        cout << "5. Ir al reactivo anterior\n";
        cout << "6. Terminar edicion\n";
        opcion = leerEntero("Selecciona una opcion: ");

        switch (opcion) {
            case 1: {
                Reactivo* nuevo = capturarReactivo();
                insertarFinal(lista, nuevo);
                lista.actual = nuevo;
                break;
            }
            case 2:
                if (lista.actual != nullptr) {
                    cout << "\nVuelve a capturar los datos del reactivo actual:\n";
                    Reactivo* editado = capturarReactivo();
                    lista.actual->pregunta = editado->pregunta;
                    for (int i = 0; i < 4; i++) lista.actual->opciones[i] = editado->opciones[i];
                    lista.actual->respuestaCorrecta = editado->respuestaCorrecta;
                    lista.actual->puntos = editado->puntos;
                    delete editado; // ya copiamos los datos, liberamos el temporal
                } else {
                    cout << "No hay reactivo para editar.\n";
                }
                break;
            case 3:
                if (lista.actual != nullptr) eliminarActual(lista);
                else cout << "No hay reactivo para eliminar.\n";
                break;
            case 4:
                if (!avanzar(lista)) cout << "Ya estas en el ultimo reactivo.\n";
                break;
            case 5:
                if (!retroceder(lista)) cout << "Ya estas en el primer reactivo.\n";
                break;
            case 6:
                break;
            default:
                cout << "Opcion invalida.\n";
        }
        if (opcion != 6) pausa();
    } while (opcion != 6);
}

/* ============================== =========================
   OPCIONES DEL MENU PRINCIPAL**
 ============================================================ */

void generarExamen() {
    asegurarCarpetaExamenes();
    ListaReactivos lista;

    cout << "\n=== GENERAR NUEVO EXAMN ===\n";
    cout << "A continuacion capturaras los reactivos del exaen.\n";
    pausa();

    editorDeReactivos(lista);

    if (lista.total == 0) {
        cout << "No se agrego ningun reactivo. No se guardara ningun archvo.\n";
        liberarLista(lista);
        return;
    }

    string nombre = leerLinea("\nNombre del archivo para guardar (sin extension): ");
    string ruta = CARPETA_EXAMENES + "/" + nombre + ".txt";

    if (guardarExamen(ruta, lista)) {
        cout << "Examn guardado correctamente en: " << ruta << "\n";
    } else {
        cout << "Ocurrio un error al guardar el examen.\n";
    }
    liberarLista(lista);
}

void modificarExamen() {
    string ruta = seleccionarExamen();
    if (ruta.empty()) return;

    ListaReactivos lista;
    if (!cargarExamen(ruta, lista)) {
        cout << "No se pudo abrir el archivo.\n";
        return;
    }

    cout << "Examen cargado correctamente (" << lista.total << " reactivos).\n";
    pausa();

    editorDeReactivos(lista);

    char respuesta = 'n';
    cout << "\nDeseas guardar los cambio? (s/n): ";
    cin >> respuesta;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (respuesta == 's' || respuesta == 'S') {
        if (guardarExamen(ruta, lista)) cout << "Cambios guardados en " << ruta << "\n";
        else cout << "Error al guardar los cambios.\n";
    } else {
        cout << "Cambios descartados.\n";
    }
    liberarLista(lista);
}

void aplicarExamen() {
    string ruta = seleccionarExamen();
    if (ruta.empty()) return;

    ListaReactivos lista;
    if (!cargarExamen(ruta, lista)) {
        cout << "No se pudo abrir el archivo.\n";
        return;
    }
    if (lista.total == 0) {
        cout << "El examen seleccionado no tiene reactivos.\n";
        liberarLista(lista);
        return;
    }

    lista.actual = lista.cabeza;
    bool terminar = false;

    while (!terminar) {
        limpiarPantalla();
        int pos = obtenerPosicionActual(lista);
        Reactivo* nodo = lista.actual;

        cout << "===== APLICANDO EXAMEN =====\n";
        cout << "Reactivo " << pos << " de " << lista.total << "\n\n";
        cout << nodo->pregunta << "\n\n";
        for (int i = 0; i < 4; i++) {
            string esperada = "op" + to_string(i + 1);
            string marca = (nodo->respuestaUsuario == esperada) ? "  <-- seleccionada" : "";
            cout << "  " << (i + 1) << ") " << nodo->opciones[i] << marca << "\n";
        }
        cout << "\n[1-4] responder   [<-] anterio   [->] siguiente   [F] finalizar examen\n";

        int tecla = leerTecla();
        if (tecla == TECLA_DERECHA) {
            avanzar(lista);
        } else if (tecla == TECLA_IZQUIERDA) {
            retroceder(lista);
        } else if (tecla >= '1' && tecla <= '4') {
            nodo->respuestaUsuario = "op" + string(1, static_cast<char>(tecla));
        } else if (tecla == 'f' || tecla == 'F') {
            terminar = true;
        }
    }

    // Calculo de resultados
    float puntosObtenidos = 0, puntosTotales = 0;
    int correctas = 0;
    Reactivo* nodo = lista.cabeza;
    while (nodo != nullptr) {
        puntosTotales += nodo->puntos;
        if (nodo->respuestaUsuario == nodo->respuestaCorrecta) {
            puntosObtenidos += nodo->puntos;
            correctas++;
        }
        nodo = nodo->siguiente;
    }

    limpiarPantalla();
    cout << "===== RESULTADOS DEL EXAMEN =====\n";
    cout << "Reactivos correctos : " << correctas << " de " << lista.total << "\n";
    cout << "Puntos obtenidos    : " << formatoPuntos(puntosObtenidos)
         << " de " << formatoPuntos(puntosTotales) << "\n";
    cout << "\nPresiona ENTER para volver al menu...";
    cin.get();

    liberarLista(lista);
}

/*========================================================
                MENU PRINCIPAL
 ============================================================ */

int main() {
    asegurarCarpetaExamenes();
    int opcion;
    do {
        limpiarPantalla();
        cout << "  ====== GENERADOR Y APLICADOR DE EXAMENES =====\n";
        cout << "\n";
        cout << " Generar examen ..... 1\n";
        cout << " Modificar examen ... 2\n";
        cout << "Aplicar examen....... 3\n";
        cout << " Salir............... 4\n";
        opcion = leerEntero("Selecciona una opcion: ");

        switch (opcion) {
            case 1: generarExamen(); break;
            case 2: modificarExamen(); break;
            case 3: aplicarExamen(); break;
            case 4: cout << "Hasta luego!\n"; break;
            default: cout << "Opcion invalida.\n";
        }
        if (opcion != 4) pausa();
    } while (opcion != 4);

    return 0;
}



















