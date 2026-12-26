#include "mensajes.h"
const char MSG_SIN_NOMBRE[] = "(sin nombre)";
#if defined MAQ_C128 || defined MAQ_MEGA65
const char MSG_AYUDA_CORTA[] = "MyEDIT " VERSION "  F1 ayuda  ESC, letra: orden";
#else
const char MSG_AYUDA_CORTA[] = "MyEDIT " VERSION "  F1 ayuda  _ y letra: orden";
#endif
const char MSG_PULSA_TECLA[] = "Pulsa una tecla ";
const char MSG_ORDEN[] = "Orden: ";
const char MSG_ORDEN_NO[] = "Orden desconocida. F1: ayuda.";
const char MSG_LLENO[] = "No cabe mas texto";
const char MSG_CLIP_LLENO[] = "Portapapeles lleno";
const char MSG_LINEA[] = "Ir a la linea: ";
const char MSG_BUSCAR[] = "Buscar: ";
const char MSG_NO_ESTA[] = "No esta";
const char MSG_SIN_PAREJA[] = "Parentesis sin pareja";
const char MSG_DESCARTAR[] = "Descartar los cambios? (S/N) ";
const char MSG_CARGAR[] = "Cargar (RETURN lista): ";
const char MSG_GUARDAR[] = "Guardar como: ";
const char MSG_CARGANDO[] = "Cargando ";
const char MSG_GUARDANDO[] = "Guardando ";
const char MSG_LEYENDO[] = "Leyendo directorio ";
const char MSG_CARGADO[] = "Cargado ";
const char MSG_GUARDADO[] = "Guardado ";
const char MSG_NOMBRE_MAL[] = "Nombre no valido";
const char MSG_SIN_UNIDAD[] = "No hay unidad 8";
const char MSG_NO_CABE[] = "No cabe; no se ha cargado nada";
const char MSG_A_MEDIAS[] = "Error de lectura; incompleto";
const char MSG_SIN_LSP[] = "No hay ficheros .LSP";
const char MSG_VACIO[] = "No hay nada que guardar";
const char MSG_SIN_SITIO[] = "No cabe en el disco: ";
const char MSG_REEMPLAZAR[] = "Ya existe. Reemplazarlo? (S/N) ";
const char MSG_ELEGIR[] = "RETURN carga   _ sale   libres: ";
const char MSG_ESCRITURA[] = "Error al escribir; incompleto";
const char MSG_REVISANDO[] = "Revisando (una tecla para): ";
const char MSG_PARADO[] = "Parado";
const char MSG_BIEN[] = "Ningun problema";
const char MSG_NO_MAS[] = "No hay mas problemas";
const char MSG_EXPR_BIEN[] = "Esta expresion esta bien";
const char MSG_FALTA_PAR[] = "Falta )";
const char MSG_PISTA[] = ", antes de linea ";
const char MSG_COMILLAS[] = "Comillas sin cerrar en esta linea";
const char MSG_SOBRA[] = "Sobra texto ";
const char MSG_LEXICO[] = "LEX ERR: ";
const char MSG_PROFUNDA[] = "Demasiado anidada";
const char MSG_EXPR_LARGA[] = "Mas de 500 letras";
const char MSG_LINEA_LARGA[] = "Linea de mas de 499 caracteres";
const char MSG_CADENA_CORTADA[] = "Aviso: la cadena se corta a 63";
const char MSG_SIMBOLO_CORTADO[] = "Aviso: el nombre se corta a 15";
const char MSG_QUOTE_SOLO[] = "Aviso: no hay nada tras '";
const char MSG_NO_LISP[] = " no esta en este disco";
const char MSG_LEX_DESBORDAMIENTO[] = "DESBORDAMIENTO";
const char MSG_AYUDA[] =
    "MyEDIT " VERSION " - editor LISP para MyLISP\n"
    "\n"
    "Cursores        moverse\n"
    "HOME            principio de linea\n"
    "MAYUS+HOME      final de linea\n"
    "F2 / F4         pagina arriba / abajo\n"
    "DEL             borrar a la izquierda\n"
    "MAYUS+DEL       borrar a la derecha\n"
    "RETURN          linea nueva, sangrada\n"
    "MAYUS+RETURN    linea nueva\n"
    "\n"
    "Ordenes: _ y despues una letra\n"
    "T B  principio, fin   H E  de linea\n"
    "U D  pagina           G  ir a linea\n"
    "K  cortar linea       Y  copiar linea\n"
    "P  pegar              M  pareja ( )\n"
    "F  buscar; vacio repite el ultimo\n"
    "L  cargar  S  guardar  A  con nombre\n"
    "C  revisar todo   X  esta expresion\n"
    "R  guardar y abrir MyLISP\n"
    "N  texto nuevo    Q  salir\n"
    "\n"
    "F3 carga F5 guarda F7 revisa F8 sigue\n";
