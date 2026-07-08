// Proyecto: AHORCADO BANCARIO
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <ctime>

using namespace std;

// [FLUJOGRAMA: Entidad principal de datos]
struct Cuenta {
    string usuario;
    string clave;
    double saldo;
};

// Prototipos de las funciones
void menuPrincipal();
void registrarUsuario();
bool iniciarSesion();
void menuBanco(Cuenta &usuarioActivo);
void jugarAhorcado(Cuenta &usuarioActivo);
void guardarEnArchivo(Cuenta c);
bool cargarUsuario(string usuario, string clave, Cuenta &usuarioEncontrado);
void actualizarSaldoEnArchivo(Cuenta usuarioModificado); 
bool usuarioExiste(string usuario);
string limpiarEspacios(string str);

int main() {
    // [FLUJOGRAMA: Inicio del programa]
    srand(time(0)); // Preparamos los numeros aleatorios para el ahorcado
    menuPrincipal();
    return 0; // [FLUJOGRAMA: Fin del programa]
}

// Funcion auxiliar: Evita que un espacio al inicio arruine la lectura
string limpiarEspacios(string str) {
    size_t inicio = str.find_first_not_of(" \t");
    if (inicio == string::npos) return ""; 
    size_t fin = str.find_last_not_of(" \t");
    return str.substr(inicio, fin - inicio + 1);
}

void menuPrincipal() {
    int opcion; 
    
    // [FLUJOGRAMA: Bucle del Menu Principal]
    while (true) {
        cout << "\n===  BIEVENIDO AL AHORCADO BANCARIO ===" << endl;
        cout << "1. Crear Cuenta" << endl;
        cout << "2. Iniciar Sesion" << endl;
        cout << "3. Salir" << endl;
        cout << "Seleccione una opcion: ";
        cin >> opcion;

        // Validacion por si el usuario ingresa una letra en lugar de numero
        if (cin.fail()) {
            cin.clear(); 
            cin.ignore(10000, '\n');
            cout << "Error: Por favor, ingrese un numero valido." << endl;
            continue;
        }
        cin.ignore(10000, '\n'); 

        // [FLUJOGRAMA: Decision - Opciones del menu]
        switch (opcion) {
            case 1:
                registrarUsuario();
                break;
            case 2:
                if (iniciarSesion()) {
                    cout << "\nSesion cerrada correctamente. Volviendo al inicio." << endl;
                }
                break;
            case 3:
                cout << "Gracias por usar el sistema." << endl;
                return; // Rompe el bucle y va al fin del main
            default:
                cout << "Opcion invalida. Intente de nuevo." << endl;
        }
    }
}

// [FLUJOGRAMA: Proceso - Verificar duplicados en la base de datos]
bool usuarioExiste(string usuarioABuscar) {
    ifstream archivoLectura("usuarios.txt");
    if (!archivoLectura.is_open()) return false; // Si no hay archivo, no hay duplicados

    string lineaDeTexto;
    
    // Recorremos el archivo linea por linea
    while (getline(archivoLectura, lineaDeTexto)) {
        if (lineaDeTexto.empty()) continue; 

        // Recorte manual de strings
        // Buscamos donde esta la primera coma para aislar el nombre de usuario
        size_t posicionComa = lineaDeTexto.find(',');
        
        if (posicionComa != string::npos) {
            // Recortamos desde el inicio (0) hasta la coma
            string nombreRegistrado = lineaDeTexto.substr(0, posicionComa);
            
            // Limpiamos espacios y comparamos
            // Comparamos el nombre del archivo con el que queremos registrar
            if (limpiarEspacios(nombreRegistrado) == usuarioABuscar) {
                archivoLectura.close();
                return true; // Si son iguales, el usuario ya existe
            }
        }
    }
    archivoLectura.close();
    return false; // No se encontro el usuario
}

void registrarUsuario() {
    Cuenta nuevaCuenta;
    
    // [FLUJOGRAMA: Entrada de datos de registro]
    cout << "\n--- REGISTRO DE CUENTA ---" << endl;
    cout << "Ingrese nuevo usuario (puedes incluir espacios): ";
    getline(cin, nuevaCuenta.usuario); 
    
    nuevaCuenta.usuario = limpiarEspacios(nuevaCuenta.usuario);

    // [FLUJOGRAMA: Validacion - Evitar comas en el nombre]
    if (nuevaCuenta.usuario.find(',') != string::npos) {
        cout << "\n[ERROR] El usuario no puede contener comas ( , )." << endl;
        return; // Regresa al menu principal
    }

    // [FLUJOGRAMA: Validacion - Evitar nombre vacio]
    if (nuevaCuenta.usuario.empty()) {
        cout << "\n[ERROR] El usuario no puede estar vacio." << endl;
        return;
    }

    // [FLUJOGRAMA: Validacion - Bloquear Usuarios Duplicados]
    if (usuarioExiste(nuevaCuenta.usuario)) {
        cout << "\n[ERROR] Esta cuenta ya es existente. No puedes duplicar usuarios." << endl;
        return; 
    }
    
    // Bucle para forzar clave de 4 caracteres
    do {
        cout << "Ingrese clave de exactamente 4 caracteres: ";
        cin >> nuevaCuenta.clave;
        cin.ignore(10000, '\n'); 
        
        if (nuevaCuenta.clave.length() != 4) {
            cout << "Error: La clave debe tener exactamente 4 caracteres. Intente de nuevo.\n" << endl;
        }
    } while (nuevaCuenta.clave.length() != 4);
    
    // [FLUJOGRAMA: Proceso - Asignar saldo inicial]
    nuevaCuenta.saldo = 500.0; 

    // [FLUJOGRAMA: Proceso - Guardar en txt]
    guardarEnArchivo(nuevaCuenta);
    cout << "Usuario registrado con exito. ¡Felicidades! Has ganado un regalo inicial de : $500.0" << endl;
}

void guardarEnArchivo(Cuenta c) {
    // ios::app asegura que agregamos al final sin borrar lo anterior
    ofstream archivoEscritura("usuarios.txt", ios::app);
    if (archivoEscritura.is_open()) {
        // Formato CSV (Valores separados por comas)
        archivoEscritura << c.usuario << "," << c.clave << "," << c.saldo << "\n";
        archivoEscritura.close();
    }
}

// [FLUJOGRAMA: Proceso - Actualizar base de datos (Retiros/Depositos/Premios)]
void actualizarSaldoEnArchivo(Cuenta usuarioModificado) {
    ifstream archivoLectura("usuarios.txt");
    vector<Cuenta> memoriaTemporal; // Usamos un vector para guardar todos los usuarios temporalmente
    string lineaDeTexto;

    if (!archivoLectura.is_open()) {
        cout << "[ERROR] No se pudo acceder a la base de datos." << endl;
        return; 
    }

    // PASO 1: Leer todos los usuarios y guardarlos en el vector
    while (getline(archivoLectura, lineaDeTexto)) {
        if (lineaDeTexto.empty()) continue;

        // Buscar las dos comas para separar los 3 datos
        size_t primeraComa = lineaDeTexto.find(',');
        if (primeraComa != string::npos) {
            size_t segundaComa = lineaDeTexto.find(',', primeraComa + 1); 
            
            if (segundaComa != string::npos) {
                // Recortar cada pieza de informacion
                string usuarioLeido = lineaDeTexto.substr(0, primeraComa);
                string claveLeida = lineaDeTexto.substr(primeraComa + 1, segundaComa - primeraComa - 1);
                string saldoLeido = lineaDeTexto.substr(segundaComa + 1);
                
                Cuenta cuentaTemporal;
                cuentaTemporal.usuario = limpiarEspacios(usuarioLeido); 
                cuentaTemporal.clave = claveLeida;
                
                // Si es el usuario que hizo el movimiento, le ponemos el saldo nuevo
                if (cuentaTemporal.usuario == usuarioModificado.usuario) {
                    cuentaTemporal.saldo = usuarioModificado.saldo; 
                } else {
                    // Si es otro usuario, le mantenemos el saldo viejo (stod convierte string a double)
                    cuentaTemporal.saldo = stod(saldoLeido); 
                }
                
                // Guardamos en la memoria RAM
                memoriaTemporal.push_back(cuentaTemporal);
            }
        }
    }
    archivoLectura.close();

    // PASO 2: Sobreescribir todo el archivo txt con los datos actualizados
    ofstream archivoEscritura("usuarios.txt");
    if (archivoEscritura.is_open()) {
        for (size_t i = 0; i < memoriaTemporal.size(); i++) {
            archivoEscritura << memoriaTemporal[i].usuario << "," 
                             << memoriaTemporal[i].clave << "," 
                             << memoriaTemporal[i].saldo << "\n";
        }
        archivoEscritura.close();
    }
}

// [FLUJOGRAMA: Proceso - Autenticacion]
bool cargarUsuario(string usuarioIngresado, string claveIngresada, Cuenta &cuentaActiva) {
    ifstream archivoLectura("usuarios.txt");
    if (!archivoLectura.is_open()) return false;

    string lineaDeTexto;
    while (getline(archivoLectura, lineaDeTexto)) {
        if (lineaDeTexto.empty()) continue;

        size_t primeraComa = lineaDeTexto.find(',');
        if (primeraComa != string::npos) {
            size_t segundaComa = lineaDeTexto.find(',', primeraComa + 1);
            
            if (segundaComa != string::npos) {
                string usuarioRegistrado = lineaDeTexto.substr(0, primeraComa);
                string claveRegistrada = lineaDeTexto.substr(primeraComa + 1, segundaComa - primeraComa - 1);
                string saldoRegistrado = lineaDeTexto.substr(segundaComa + 1);
                
                // Si coinciden usuario y contraseña
                if (limpiarEspacios(usuarioRegistrado) == usuarioIngresado && claveRegistrada == claveIngresada) {
                    cuentaActiva.usuario = limpiarEspacios(usuarioRegistrado);
                    cuentaActiva.clave = claveRegistrada;
                    cuentaActiva.saldo = stod(saldoRegistrado); // Convertimos el string a double
                    archivoLectura.close();
                    return true; // Inicio de sesion exitoso
                }
            }
        }
    }
    archivoLectura.close();
    return false; // Credenciales incorrectas
}

bool iniciarSesion() {
    string usuarioAIngresar, claveAIngresar;
    Cuenta cuentaSesion; 
    
    // [FLUJOGRAMA: Entrada de Login]
    cout << "\n--- INICIO DE SESION ---" << endl;
    cout << "User: ";
    getline(cin, usuarioAIngresar); 
    usuarioAIngresar = limpiarEspacios(usuarioAIngresar); 

    cout << "Clave: ";
    cin >> claveAIngresar;
    cin.ignore(10000, '\n'); 

    // [FLUJOGRAMA: Decision - Credenciales correctas?]
    if (cargarUsuario(usuarioAIngresar, claveAIngresar, cuentaSesion)) {
        cout << "\nBienvenido/a, " << cuentaSesion.usuario << "!" << endl;
        // Pasamos al menu bancario interno
        menuBanco(cuentaSesion);
        return true;
    } else {
        cout << "Usuario o clave incorrectos." << endl;
        return false;
    }
}

// [FLUJOGRAMA: Submenu - Operaciones Bancarias]
void menuBanco(Cuenta &usuarioActivo) {
    int opcionBancaria;
    
    while (true) {
        cout << "\n--- AHORCADO BANCARIO ---" << endl;
        cout << "Saldo actual: $" << usuarioActivo.saldo << endl;
        cout << "1. Retirar dinero" << endl;
        cout << "2. Depositar dinero" << endl; 
        cout << "3. Jugar al Ahorcado (Cuesta $50, gana $150)" << endl;
        cout << "4. Cerrar sesion" << endl;
        cout << "Seleccione una opcion: ";
        cin >> opcionBancaria;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Opcion no valida. Ingrese un numero." << endl;
            continue;
        }
        cin.ignore(10000, '\n'); 

        // [FLUJOGRAMA: Decision - Retiro]
        if (opcionBancaria == 1) {
            int montoRetiro;
            cout << " ¿ Cual es tu monto a retirar ?: $";
            cin >> montoRetiro;

            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Monto invalido." << endl;
                continue;
            }
            cin.ignore(10000, '\n');

            // [FLUJOGRAMA: Validacion - Fondos suficientes y multiplo de 5]
            if (montoRetiro > 0 && montoRetiro <= usuarioActivo.saldo) {
                if (montoRetiro % 5 != 0) {
                    cout << "Error: Solo se puede retirar en multiplos de 5." << endl;
                } else {
                    usuarioActivo.saldo -= montoRetiro;
                    actualizarSaldoEnArchivo(usuarioActivo);
                    cout << "Retiro exitoso. Su saldo actual es de: $" << usuarioActivo.saldo << endl;
                }
            } else {
                cout << "Fondos insuficientes o monto invalido." << endl;
            }
        }
        // [FLUJOGRAMA: Decision - Deposito (Acepta centavos)]
        else if (opcionBancaria == 2) {
            double depositoRealizado;
            cout << " ¿ Cual es tu monto a depositar ?: $";
            cin >> depositoRealizado;

            if (cin.fail()) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Monto invalido." << endl;
                continue;
            }
            cin.ignore(10000, '\n');
            
            // [FLUJOGRAMA: Validacion - Deposito minimo 5 dolares]
            if (depositoRealizado >= 5.0) {
                usuarioActivo.saldo += depositoRealizado;
                actualizarSaldoEnArchivo(usuarioActivo);
                cout << "Deposito exitoso. Su saldo actual es de: $" << usuarioActivo.saldo << endl;
            } else {
                cout << "Error: El monto minimo para depositar es de $5.00." << endl;
            }
        }
        // [FLUJOGRAMA: Decision - Minijuego]
        else if (opcionBancaria == 3) {
            if (usuarioActivo.saldo >= 50.0) {
                usuarioActivo.saldo -= 50.0; // Cobro de la entrada al juego
                actualizarSaldoEnArchivo(usuarioActivo); 
                jugarAhorcado(usuarioActivo); 
            } else {
                cout << "No tienes suficiente saldo para jugar ($50)." << endl;
            }
        } 
        else if (opcionBancaria == 4) {
            return; // Cierra sesion y regresa al menu principal
        }
        else {
            cout << "Opcion no valida." << endl;
        }
    }
}

// [FLUJOGRAMA: Subsistema - Minijuego Ahorcado]
void jugarAhorcado(Cuenta &usuarioActivo) {
    string palabrasDisponibles[5] = {"banco", "dinero", "ahorro", "credito", "tarjeta"};
    string palabraSecreta = palabrasDisponibles[rand() % 5];
    string palabraOculta(palabraSecreta.length(), '_');
    
    string historialLetras = ""; 
    int intentosRestantes = 6;
    char letraIngresada;
    bool jugadorGano = false;

    cout << "\n=== AHORCADO BANCARIO  ===" << endl;
    cout << "Adivina la palabra relacionada con finanzas." << endl;

    // [FLUJOGRAMA: Bucle - Mientras tenga intentos y no haya ganado]
    while (intentosRestantes > 0 && !jugadorGano) {
        cout << "\nPalabra: ";
        for (size_t i = 0; i < palabraOculta.length(); i++) {
            cout << palabraOculta[i] << " ";
        }
        
        cout << "\nIntentos restantes: " << intentosRestantes << endl;
        cout << "Introduce una letra: ";
        cin >> letraIngresada;
        cin.ignore(10000, '\n');

      
        // Usamos los rangos de la tabla ASCII para obligar a que sea una letra y no un numero.
        if (!((letraIngresada >= 'a' && letraIngresada <= 'z') || (letraIngresada >= 'A' && letraIngresada <= 'Z'))) {
            cout << "Error: Por favor introduce una letra valida (A-Z)." << endl;
            continue; // Obligamos a repetir el ciclo sin restar intentos
        }

        // Convertimos a minuscula matematicamente sumando 32 (Logica de tabla ASCII)
        if (letraIngresada >= 'A' && letraIngresada <= 'Z') {
            letraIngresada = letraIngresada + 32;
        }

        // [FLUJOGRAMA: Validacion - Evitar letras repetidas (Error del ahorcado)]
        // Buscamos si la letra ingresada ya existe en el historial
        if (historialLetras.find(letraIngresada) != string::npos) {
            cout << "¡Ya habias intentado la letra '" << letraIngresada << "'! Elige otra." << endl;
            continue; 
        }
        
        // Guardamos la letra en el historial
        historialLetras += letraIngresada;

        // [FLUJOGRAMA: Proceso - Verificar si la letra existe en la palabra secreta]
        bool fueAcierto = false;
        for (size_t i = 0; i < palabraSecreta.length(); i++) {
            if (palabraSecreta[i] == letraIngresada) {
                palabraOculta[i] = letraIngresada; // Revelamos la letra
                fueAcierto = true;
            }
        }

        if (!fueAcierto) {
            intentosRestantes--; // Solo restamos intento si falla
            cout << "Letra incorrecta!" << endl;
        } else {
            cout << "Buen acierto!" << endl;
        }

        // [FLUJOGRAMA: Decision - Victoria]
        if (palabraOculta == palabraSecreta) {
            jugadorGano = true;
        }
    }

    // [FLUJOGRAMA: Fin del Minijuego - Resultados]
    if (jugadorGano) {
        cout << "\nFelicidades! Ganaste. La palabra era: " << palabraSecreta << endl;
        usuarioActivo.saldo += 150.0; // Entregamos premio
        actualizarSaldoEnArchivo(usuarioActivo); 
        cout << "Se han depositado $150 en tu cuenta! Saldo actual: $" << usuarioActivo.saldo << endl;
    } else {
        cout << "\nPerdiste! Te quedaste sin intentos. La palabra era: " << palabraSecreta << endl;
    }
}