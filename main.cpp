// main.cpp
// Reproductor de audio basico con lista doblemente enlazada circular
// Metodos agregados: buscar, eliminar, editar, ordenar
// Sin tildes en salidas para evitar problemas de codificacion en consola

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <mmsystem.h>
#include <iomanip>

using namespace std;

// Si usas Visual Studio, la siguiente linea enlaza winmm.lib automaticamente.
// Si usas MinGW/Dev-C++/Code::Blocks agrega -lwinmm en las opciones del linker.
#pragma comment(lib, "winmm.lib")

struct Song {
    int index;
    string name;
    string artist;
    string duration;
    string album;
    string genre;
    string file;   // nombre del archivo .wav (ej: DontCry.wav)
    Song* next;
    Song* prev;
    Song(int idx = 0) : index(idx), next(nullptr), prev(nullptr) {}
};

class Playlist {
private:
    Song* head;
    Song* current;
    int count;

public:
    Playlist() : head(nullptr), current(nullptr), count(0) {}
    ~Playlist() { clear(); }

    void clear() {
        if (!head) return;
        Song* tmp = head->next;
        while (tmp != head) {
            Song* t = tmp;
            tmp = tmp->next;
            delete t;
        }
        delete head;
        head = nullptr;
        current = nullptr;
        count = 0;
    }

    // Agrega al final (mantiene circularidad). Si index<=0 se asigna automaticamente.
    void addSong(int index, const string& name, const string& artist,
                 const string& duration, const string& album,
                 const string& genre, const string& file) {
        Song* newSong = new Song(index);
        newSong->name = name;
        newSong->artist = artist;
        newSong->duration = duration;
        newSong->album = album;
        newSong->genre = genre;
        newSong->file = file;

        // asignar indice automatico si no se proporciono uno valido
        if (index <= 0) {
            newSong->index = count + 1;
        }

        if (!head) {
            head = newSong;
            head->next = head;
            head->prev = head;
            current = head;
        } else {
            Song* tail = head->prev;
            tail->next = newSong;
            newSong->prev = tail;
            newSong->next = head;
            head->prev = newSong;
        }
        count++;
    }

    // Cargar canciones desde archivo texto (ignora el indice que haya en el archivo y reasigna)
    void loadFromFile(const string& filename) {
        ifstream infile(filename);
        if (!infile.is_open()) {
            cout << "No se pudo abrir el archivo de canciones: " << filename << endl;
            cout << "Asegurate de que " << filename << " existe en la carpeta del ejecutable." << endl;
            return;
        }

        clear(); // limpiar playlist antes de cargar

        string line;
        while (getline(infile, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string token;
            // leer y descartar indice del archivo
            getline(ss, token, ',');
            string name, artist, duration, album, genre, file;
            getline(ss, name, ',');
            getline(ss, artist, ',');
            getline(ss, duration, ',');
            getline(ss, album, ',');
            getline(ss, genre, ',');
            getline(ss, file, ','); // si queda vacio, file = ""
            // recortar espacios iniciales
            if (!name.empty() && name[0] == ' ') name.erase(0, 1);
            if (!artist.empty() && artist[0] == ' ') artist.erase(0, 1);
            if (!file.empty() && file[0] == ' ') file.erase(0, 1);

            // index=0 para que addSong asigne automaticamente
            addSong(0, name, artist, duration, album, genre, file);
        }
        infile.close();

        // Reasignar indices secuenciales (por si)
        reassignIndices();
    }

    void reassignIndices() {
        if (!head) return;
        int idx = 1;
        Song* tmp = head;
        do {
            tmp->index = idx++;
            tmp = tmp->next;
        } while (tmp != head);
        count = idx - 1;
    }

    // Mostrar lista en modo tabla (sin tildes)
    void printList() {
        system("cls");
        cout << "---------------------------------------------------------------\n";
        cout << left << setw(5) << "ID" << setw(30) << "Cancion"
             << setw(22) << "Artista" << setw(8) << "Durac." << endl;
        cout << "---------------------------------------------------------------\n";

        if (!head) {
            cout << "No hay canciones cargadas.\n";
            return;
        }

        Song* temp = head;
        do {
            string pref = (temp == current) ? ">> " : "   ";
            cout << pref << left << setw(3) << temp->index
                 << setw(30) << temp->name
                 << setw(22) << temp->artist
                 << setw(8)  << temp->duration << endl;
            temp = temp->next;
        } while (temp != head);

        cout << "---------------------------------------------------------------\n";
        // Mostrar informacion de la cancion actual (seccion inferior)
        if (current) {
            cout << "\nIndice: " << current->index << "  Nombre: " << current->name
                 << "  Album: " << current->album << "  Genero: " << current->genre << endl;
        }
    }

    // Reproducir la cancion actual (usa PlaySoundA y muestra barra segun duracion real)
    void playCurrent() {
        if (!current) {
            cout << "No hay canciones para reproducir.\n";
            return;
        }

        // Verificar archivo .wav
        ifstream f(current->file.c_str());
        if (!f.good()) {
            cout << "No se encuentra el archivo: " << current->file << endl;
            cout << "Asegurate de que el archivo .wav este en la misma carpeta que el .exe\n";
            return;
        }
        f.close();

        printList();
        cout << "\nReproduciendo: " << current->name << " - " << current->artist << endl;
        cout << "\t<-\t||\t->";
        // Inicia reproduccion asincrona
        PlaySoundA(current->file.c_str(), NULL, SND_FILENAME | SND_ASYNC);

        // ---- CONVERSION DE DURACION (mm:ss → segundos) ----
        int min = 0, seg = 0;
        char sep;
        stringstream dur(current->duration);
        dur >> min >> sep >> seg;
        int totalSeg = (min * 60) + seg;
        if (totalSeg <= 0) totalSeg = 180; // valor por defecto si no se pudo leer

        // ---- BARRA DE PROGRESO REAL ----
        const int barras = 40;  // cantidad de bloques en la barra
        int interval = totalSeg * 1000 / barras;  // ms entre cada bloque

        for (int i = 0; i <= barras; ++i) {
            cout << "\r0:00\t";
            for (int j = 0; j < barras; ++j) {
                if (j <= i) cout << " -";
                else cout << "  ";
            }
            cout << "> " << setw(3) << (i * 100 / barras) << "%" << flush;
            Sleep(interval);
        }
        cout << endl;

        // Detiene la cancion automaticamente al terminar
        PlaySoundA(NULL, NULL, 0);
        cout << "Reproduccion finalizada.\n";
    }

    void stop() {
        // Detener cualquier sonido reproducido por PlaySound
        PlaySoundA(NULL, NULL, 0);
        cout << "\nReproduccion detenida.\n";
    }

    void next() {
        if (!current) return;
        current = current->next;
    }

    void prev() {
        if (!current) return;
        current = current->prev;
    }

    int size() { return count; }

    // ----- BUSCAR por indice -----
    Song* findByIndex(int idx) {
        if (!head) return nullptr;
        Song* tmp = head;
        do {
            if (tmp->index == idx) return tmp;
            tmp = tmp->next;
        } while (tmp != head);
        return nullptr;
    }

    // ----- BUSCAR por nombre (primer match, case-insensitive parcial) -----
    Song* findByName(const string& name) {
        if (!head) return nullptr;
        string target = name;
        // to lower helper
        auto toLower = [](string s){ for(char &c: s) c = tolower(c); return s; };
        string ttarget = toLower(target);
        Song* tmp = head;
        do {
            string nm = toLower(tmp->name);
            if (nm.find(ttarget) != string::npos) return tmp;
            tmp = tmp->next;
        } while (tmp != head);
        return nullptr;
    }

    // ----- ELIMINAR por indice -----
    bool removeSong(int idx) {
        if (!head) return false;
        Song* node = findByIndex(idx);
        if (!node) return false;

        if (node->next == node) {
            // unico elemento
            delete node;
            head = nullptr;
            current = nullptr;
            count = 0;
            return true;
        }

        // reconectar vecinos
        node->prev->next = node->next;
        node->next->prev = node->prev;

        // si era head mover head
        if (node == head) head = node->next;
        // si era current mover current a siguiente
        if (node == current) current = node->next;

        delete node;
        count--;

        // reasignar indices secuenciales para mantener consistencia
        reassignIndices();
        return true;
    }

    // ----- EDITAR por indice (interactivo por consola) -----
    bool editSong(int idx) {
        Song* s = findByIndex(idx);
        if (!s) return false;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Editando cancion (dejar vacio para no cambiar). \n";
        cout << "Nombre actual: " << s->name << "\nNuevo nombre: ";
        string tmp;
        getline(cin, tmp);
        if (!tmp.empty()) s->name = tmp;

        cout << "Artista actual: " << s->artist << "\nNuevo artista: ";
        getline(cin, tmp);
        if (!tmp.empty()) s->artist = tmp;

        cout << "Duracion actual: " << s->duration << "\nNueva duracion (mm:ss): ";
        getline(cin, tmp);
        if (!tmp.empty()) s->duration = tmp;

        cout << "Album actual: " << s->album << "\nNuevo album: ";
        getline(cin, tmp);
        if (!tmp.empty()) s->album = tmp;

        cout << "Genero actual: " << s->genre << "\nNuevo genero: ";
        getline(cin, tmp);
        if (!tmp.empty()) s->genre = tmp;

        cout << "Archivo actual: " << s->file << "\nNuevo archivo (.wav): ";
        getline(cin, tmp);
        if (!tmp.empty()) s->file = tmp;

        cout << "Cancion editada correctamente.\n";
        return true;
    }

    // ----- ORDENAR por nombre ascendente -----
    void sortByName() {
        if (!head || head->next == head) {
            cout << "No hay suficientes canciones para ordenar.\n";
            return;
        }

        // extraer punteros en vector
        vector<Song*> vec;
        Song* tmp = head;
        do {
            vec.push_back(tmp);
            tmp = tmp->next;
        } while (tmp != head);

        // ordenar por nombre (case-insensitive)
        auto toLower = [](string s){ for(char &c: s) c = tolower(c); return s; };
        sort(vec.begin(), vec.end(), [&](Song* a, Song* b){
            return toLower(a->name) < toLower(b->name);
        });

        // reconstruir enlaces circulares
        int n = (int)vec.size();
        for (int i = 0; i < n; ++i) {
            vec[i]->next = vec[(i+1)%n];
            vec[i]->prev = vec[(i-1+n)%n];
        }

        // nueva cabeza = primero del vector
        head = vec[0];
        current = head;

        // reasignar indices secuenciales
        reassignIndices();

        cout << "Lista ordenada por nombre (ascendente).\n";
        printList();
    }

    // ----- Mostrar informacion de una cancion -----
    void showSongInfo(Song* s) {
        if (!s) { cout << "No se encontro la cancion.\n"; return; }
        cout << "ID: " << s->index << "\nNombre: " << s->name
             << "\nArtista: " << s->artist << "\nDuracion: " << s->duration
             << "\nAlbum: " << s->album << "\nGenero: " << s->genre
             << "\nArchivo: " << s->file << "\n";
    }

    // ----- Guardar lista en archivo (opcional) -----
    void saveToFile(const string& filename) {
        ofstream outfile(filename);
        if (!outfile.is_open()) {
            cout << "No se pudo crear/abrir el archivo para guardar.\n";
            return;
        }
        if (!head) { outfile.close(); return; }
        Song* tmp = head;
        do {
            // formato: index,name,artist,duration,album,genre,file
            outfile << tmp->index << "," << tmp->name << "," << tmp->artist << ","
                    << tmp->duration << "," << tmp->album << "," << tmp->genre << ","
                    << tmp->file << "\n";
            tmp = tmp->next;
        } while (tmp != head);
        outfile.close();
        cout << "Lista guardada en " << filename << "\n";
    }
};

int main() {
    Playlist lista;

    // cargar desde archivo
    lista.loadFromFile("canciones.txt"); // coloca 'canciones.txt' con el formato indicado

    int opcion = 0;
    do {
        lista.printList();
        cout << "\nMenu:\n";
        cout << "1 - Reproducir cancion actual\n";
        cout << "2 - Siguiente\n";
        cout << "3 - Anterior\n";
        cout << "4 - Detener reproduccion\n";
        cout << "5 - Recargar canciones desde canciones.txt (sobrescribe lista)\n";
        cout << "6 - Buscar por ID\n";
        cout << "7 - Buscar por nombre\n";
        cout << "8 - Eliminar por ID\n";
        cout << "9 - Editar por ID\n";
        cout << "10 - Ordenar por nombre (A-Z)\n";
        cout << "11 - Guardar lista en archivo (canciones_export.txt)\n";
        cout << "12 - Mostrar info de cancion por ID\n";
        cout << "13 - Salir\n";
        cout << "Selecciona una opcion: ";
        cin >> opcion;

        switch (opcion) {
        case 1:
            lista.playCurrent();
            break;
        case 2:
            lista.next();
            lista.playCurrent();
            break;
        case 3:
            lista.prev();
            lista.playCurrent();
            break;
        case 4:
            lista.stop();
            break;
        case 5:
            cout << "Recargando desde archivo...\n";
            lista.loadFromFile("canciones.txt");
            Sleep(800);
            break;
        case 6: {
            int id; cout << "Ingrese ID a buscar: "; cin >> id;
            Song* s = lista.findByIndex(id);
            if (s) lista.showSongInfo(s);
            else cout << "No se encontro ID.\n";
            break;
        }
        case 7: {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            string term;
            cout << "Ingrese texto a buscar en nombre: ";
            getline(cin, term);
            Song* s = lista.findByName(term);
            if (s) lista.showSongInfo(s);
            else cout << "No se encontro coincidencia.\n";
            break;
        }
        case 8: {
            int id; cout << "Ingrese ID a eliminar: "; cin >> id;
            if (lista.removeSong(id)) cout << "Cancion eliminada.\n";
            else cout << "No se pudo eliminar (ID no encontrado).\n";
            break;
        }
        case 9: {
            int id; cout << "Ingrese ID a editar: "; cin >> id;
            if (!lista.editSong(id)) cout << "No se encontro ID.\n";
            break;
        }
        case 10:
            lista.sortByName();
            break;
        case 11:
            lista.saveToFile("canciones_export.txt");
            break;
        case 12: {
            int id; cout << "Ingrese ID: "; cin >> id;
            Song* s = lista.findByIndex(id);
            if (s) lista.showSongInfo(s);
            else cout << "No encontrado.\n";
            break;
        }
        case 13:
            lista.stop();
            cout << "Saliendo...\n";
            break;
        default:
            cout << "Opcion invalida.\n";
        }

        if (opcion != 13) {
            cout << "Presiona Enter para continuar...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
        }
    } while (opcion != 13);

    return 0;
}
