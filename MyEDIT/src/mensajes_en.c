#include "mensajes.h"
const char MSG_SIN_NOMBRE[] = "(no name)";
#if defined MAQ_C128 || defined MAQ_MEGA65
const char MSG_AYUDA_CORTA[] = "MyEDIT " VERSION "  F1 help  ESC, then a letter";
#else
const char MSG_AYUDA_CORTA[] = "MyEDIT " VERSION "  F1 help  _, then a letter";
#endif
const char MSG_PULSA_TECLA[] = "Press any key ";
const char MSG_ORDEN[] = "Command: ";
const char MSG_ORDEN_NO[] = "Unknown command. F1 for help.";
const char MSG_LLENO[] = "Text memory is full";
const char MSG_CLIP_LLENO[] = "Clipboard is full";
const char MSG_LINEA[] = "Go to line: ";
const char MSG_BUSCAR[] = "Find: ";
const char MSG_NO_ESTA[] = "Not found";
const char MSG_SIN_PAREJA[] = "No matching parenthesis";
const char MSG_DESCARTAR[] = "Discard changes? (Y/N) ";
const char MSG_CARGAR[] = "Load (RETURN: list): ";
const char MSG_GUARDAR[] = "Save as: ";
const char MSG_CARGANDO[] = "Loading ";
const char MSG_GUARDANDO[] = "Saving ";
const char MSG_LEYENDO[] = "Reading directory ";
const char MSG_CARGADO[] = "Loaded ";
const char MSG_GUARDADO[] = "Saved ";
const char MSG_NOMBRE_MAL[] = "Bad file name";
const char MSG_SIN_UNIDAD[] = "No drive 8";
const char MSG_NO_CABE[] = "File too big; nothing loaded";
const char MSG_A_MEDIAS[] = "Read error; file incomplete";
const char MSG_SIN_LSP[] = "No .LSP files on this disk";
const char MSG_VACIO[] = "Nothing to save";
const char MSG_SIN_SITIO[] = "Not enough disk space: ";
const char MSG_REEMPLAZAR[] = "File exists. Replace it? (Y/N) ";
const char MSG_ELEGIR[] = "RETURN load   _ cancel   free: ";
const char MSG_ESCRITURA[] = "Write error; file incomplete";
const char MSG_REVISANDO[] = "Checking (any key stops): ";
const char MSG_PARADO[] = "Stopped";
const char MSG_BIEN[] = "No problems found";
const char MSG_NO_MAS[] = "No more problems";
const char MSG_EXPR_BIEN[] = "This expression is fine";
const char MSG_FALTA_PAR[] = "Missing )";
const char MSG_PISTA[] = ", before line ";
const char MSG_COMILLAS[] = "Quote \" not closed on this line";
const char MSG_SOBRA[] = "Extra text ";
const char MSG_LEXICO[] = "LEX ERR: ";
const char MSG_PROFUNDA[] = "Nested too deeply";
const char MSG_EXPR_LARGA[] = "Over 500 characters";
const char MSG_LINEA_LARGA[] = "Line over 499 characters";
const char MSG_CADENA_CORTADA[] = "Warning: string cut to 63 characters";
const char MSG_SIMBOLO_CORTADO[] = "Warning: name cut to 15 characters";
const char MSG_QUOTE_SOLO[] = "Warning: nothing after '";
const char MSG_NO_LISP[] = " is not on this disk";
const char MSG_LEX_DESBORDAMIENTO[] = "overflow";
const char MSG_AYUDA[] =
    "MyEDIT " VERSION " - LISP editor for MyLISP\n"
    "\n"
    "Cursor keys     move\n"
    "HOME            start of line\n"
    "SHIFT+HOME      end of line\n"
    "F2 / F4         page up / down\n"
    "DEL             delete left\n"
    "SHIFT+DEL       delete right\n"
    "RETURN          new line, indented\n"
    "SHIFT+RETURN    new line\n"
    "\n"
    "Commands: _ and then a letter\n"
    "T B  top, bottom    H E  line ends\n"
    "U D  page up, down  G  go to line\n"
    "K  cut line         Y  copy line\n"
    "P  paste            M  match ( )\n"
    "F  find; empty repeats the last one\n"
    "L  load      S  save     A  save as\n"
    "C  check all   X  this expression\n"
    "R  save and run MyLISP\n"
    "N  new text    Q  quit\n"
    "\n"
    "F3 load  F5 save  F7 check  F8 next\n";
