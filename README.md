# Echo Vault - Multi-Client Key-Value Store Server

Sichere, verteilte Key-Value Store mit Thread-Sicherheit, Verschlüsselung und Datenpersistenz.

## Neue Features 🔒

### 1. **Thread-Sicherheit** (`std::mutex`)
   - Sichere Datenzugriffe durch Mutex-Schutz
   - Mehrere Clients können gleichzeitig auf den Speicher zugreifen
   - Keine Datenverfälschung oder Race Conditions
   - Lock-Guard für automatische Entsperrung

### 2. **Datenpersistenz** (JSON-basiert)
   - Automatisches Speichern nach jedem SET/DELETE
   - JSON-Linien-Format (eine Eintrag pro Zeile)
   - Backup-Sicherheit mit atomarem Rename
   - Automatisches Laden beim Server-Start
   - Dateiname: `vault_data.json`

### 3. **XOR-Verschlüsselung**
   - Einfacher aber effektiver Verschlüsselungsalgorithmus
   - Hex-kodierte Ausgabe für sichere Speicherung
   - Automatische Verschlüsselung bei SET
   - Automatische Entschlüsselung bei GET/LIST
   - Verschlüsselungsschlüssel: `EchoVault2026SecretKey`

## Architektur

### Komponenten

- **server.cpp**: Multi-threaded TCP Server mit integriertem Key-Value Store
  - Thread-safe Datenzugriff mit `std::mutex`
  - Behandelt mehrere Clients gleichzeitig
  
- **command_parser.h**: Modularer Befehls-Parser
  - Kommandovalidierung und -parsing
  - Getrennte Ausführungslogik für jeden Befehl
  - Unterstützt: SET, GET, DELETE, LIST, HELP, SAVE
  - Integrierte Verschlüsselung/Entschlüsselung
  
- **persistence.h**: Persistierungs-Modul
  - Laden/Speichern von verschlüsselten Daten
  - Backup-Sicherheit
  - Thread-sichere Dateizugriffe
  
- **encryption.h**: Verschlüsselungs-Modul
  - XOR-basierte Verschlüsselung
  - Hex-Kodierung für sichere Speicherung
  
- **client.cpp**: TCP Client zum Senden von Befehlen
  - Einfache Befehlsausführung
  
- **test_concurrent.sh**: Automatisiertes Test-Skript
  - Concurrent-Access-Tests
  - Multi-Client Stress-Tests

## Compilieren

```bash
g++ -std=c++17 -fdiagnostics-color=always -g server.cpp -o server
g++ -std=c++17 -g client.cpp -o client
```

**Voraussetzungen:**
- g++ mit C++17 Support
- POSIX Threads (pthread)
- Linux/Unix System

## Starten

### Server
```bash
./server
```

Der Server gibt folgende Ausgabe:
```
╔═══════════════════════════════════════════════════╗
║         Echo Vault - Multi-Client Server         ║
║       Listening on TCP port 8080                  ║
║  ✓ Thread-Safe | ✓ Encrypted | ✓ Persistent    ║
║  Commands: SET, GET, DELETE, LIST, SAVE, HELP   ║
╚═══════════════════════════════════════════════════╝
```

### Client
Öffne ein/mehrere weitere Terminals:

```bash
./client SET key value    # Speichert ein Key-Value Paar (verschlüsselt)
./client GET key          # Ruft einen Wert ab (entschlüsselt)
./client DELETE key       # Löscht einen Schlüssel
./client LIST             # Listet alle Keys auf (Werte entschlüsselt)
./client SAVE             # Speichert Daten manuell auf Disk
./client HELP             # Zeigt Hilfe an
```

## Automatische Persistenz

Nach jedem SET oder DELETE-Befehl werden die Daten **automatisch** in `vault_data.json` gespeichert. 
Die Daten sind dabei verschlüsselt und können nicht ohne den Schlüssel gelesen werden.

## Protokoll

Das Server-Client-Protokoll basiert auf einfachen Text-Befehlen (case-insensitive). 
Alle Werte werden **automatisch verschlüsselt** bei der Speicherung und **entschlüsselt** beim Abrufen.

### SET - Einen Wert speichern (verschlüsselt & persistent)
```bash
./client SET username tomtest
./client SET database "postgresql connection string"
```

**Antwort:**
- `OK: Key 'username' set and persisted` (Erfolg - Auto-Speicherung)
- `WARN: Key 'username' set but persistence failed` (Warnung)
- `ERROR: SET requires key and value` (Fehler)

### GET - Einen Wert abrufen (automatisch entschlüsselt)
```bash
./client GET username
./client GET database
```

**Antwort:**
- `OK: tomtest` (Erfolg - Wert wird entschlüsselt zurückgegeben)
- `ERROR: Key 'username' not found` (Fehler)

### DELETE - Einen Schlüssel löschen (persistent)
```bash
./client DELETE username
```

**Antwort:**
- `OK: Key 'username' deleted and persisted` (Erfolg)
- `ERROR: Key 'username' not found` (Fehler)

### LIST - Alle Keys auflisten (mit Anzahl)
```bash
./client LIST
```

**Antwort:**
```
OK: Current keys (3):
  user1 = alice
  user2 = bob
  user3 = charlie
```

### SAVE - Manuelles Speichern
```bash
./client SAVE
```

**Antwort:**
- `OK: Data saved to disk` (Erfolg)
- `ERROR: Failed to save data to disk` (Fehler)

### HELP - Hilfe anzeigen
```bash
./client HELP
```

**Antwort:**
```
Echo Vault Commands:
  SET <key> <value>  - Set a key-value pair (encrypted, auto-saved)
  GET <key>          - Get value for a key (decrypted)
  DELETE <key>       - Delete a key (auto-saved)
  LIST               - List all keys and values (decrypted)
  SAVE               - Manually save data to disk
  HELP               - Show this help message
```

## Beispielablauf

```bash
# Terminal 1: Server starten
./server

# Terminal 2: Befehle ausführen
./client SET user alice
./client SET password secret123
./client GET user           # Gibt: OK: alice
./client GET password       # Gibt: OK: secret123
./client LIST              # Listet alle Keys auf

# Terminal 3: Gleichzeitig Daten hinzufügen (Multi-Client)
./client SET user1 data1 &
./client SET user2 data2 &
./client SET user3 data3 &
./client DELETE password   # Andere Clients können gleichzeitig arbeiten
./client LIST              # Zeigt alle gespeicherten Daten
```

## Multi-Client Fähigkeiten

Der Server kann mehrere Clients **gleichzeitig** verarbeiten:

- **Thread-Safety**: Jeder Client wird in einem separaten Thread bearbeitet
- **Mutex-Schutz**: Die `data_mutex` schützt die Unordered-Map vor Race Conditions
- **Skalierbarkeit**: Unbegrenzte Anzahl gleichzeitiger Verbindungen (OS-abhängig)

**Test mit mehreren Clients:**
```bash
# Terminal 1: Server
./server

# Terminal 2-5: Gleichzeitige Client-Befehle
./client SET key1 value1 &
./client SET key2 value2 &
./client GET key1 &
./client DELETE key1 &
wait  # Warte auf alle Background-Prozesse
```

## Befehls-Parser (`command_parser.h`)

Der Parser ist als separate Header-Datei implementiert:

- **Modular**: Leicht erweiterbar mit neuen Befehlen
- **Validierung**: Validiert Eingaben vor Ausführung
- **Error Handling**: Aussagekräftige Fehlermeldungen
- **Thread-Safe**: Kann von mehreren Threads aufgerufen werden

### Struktur
```cpp
Command cmd = CommandParser::parse(input);
if (cmd.isValid) {
    std::string response = CommandParser::execute(cmd);
}
```

## Technische Details

### Threading
- **Server-Thread**: Nimmt Verbindungen an und erstellt neue Threads
- **Client-Threads**: Ein Thread pro Client-Verbindung
- **Detached Threads**: Clients können unabhängig laufen
- **Mutex**: Synchronisiert Zugriff auf die `data` Map

### Performance
- In-Memory Speicherung: O(1) durchschnittliche Zugriffszeit
- Unbegrenzte gleichzeitige Clients: Nur durch OS-Limits begrenzt
- Minimale Lock-Zeit: Nur während Datenzugriff

### Speicherverbrauch
- Minimal: Nur für gespeicherte Key-Value Paare
- Keine persistente Speicherung: Daten gehen beim Neustart verloren

## Zukünftige Erweiterungen

- [ ] Persistente Speicherung (Disk/SQLite)
- [ ] Authentifizierung & Autorisierung
- [ ] Ablauf von Keys (TTL)
- [ ] Transaktionsunterstützung
- [ ] Replikation & Clustering
- [ ] Wildcard-Queries für Keys
- [ ] Performance-Monitoring
- [ ] Persistente Verbindungen

## Fehlerbehandlung

Alle Fehler werden mit `ERROR: ` Prefix zurückgesendet:

```bash
./client INVALID          # ERROR: Unknown command: INVALID
./client SET              # ERROR: SET requires key and value
./client GET noexist      # ERROR: Key 'noexist' not found
./client DELETE noexist   # ERROR: Key 'noexist' not found
```

## Lizenz

Beispiel-Projekt
