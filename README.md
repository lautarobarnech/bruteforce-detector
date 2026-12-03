# bruteforce-detector

> Estado: en desarrollo

Detector de ataques de fuerza bruta por SSH, escrito en C++.

## Estado actual

Hoy el programa lee un archivo de log de SSH y:

- **cuenta el total de intentos fallidos de contraseña**, y
- **los agrupa por IP**: muestra cuántos intentos vinieron de cada dirección.

Reconoce los formatos reales más comunes de OpenSSH (ver [Entrada](#entrada)), no se deja engañar por nombres de usuario manipulados y no se detiene ante líneas mal formadas (ver [Líneas mal formadas](#líneas-mal-formadas)).

Todavía **no** analiza la hora de cada intento (no aplica la ventana de tiempo), no marca IPs como sospechosas según un umbral y no detecta logins exitosos. Eso es el objetivo de las próximas versiones (ver [Objetivo](#objetivo)).

## Cómo compilar y usar

Compilar:

```
g++ -std=c++17 -Wall -o bruteforce-detector src/main.cpp
```

Usar:

```
./bruteforce-detector samples/auth.log
```

Salida actual:

```
192.0.2.10: 2
198.51.100.7: 4
203.0.113.5: 7
Intentos Fallidos: 13
```

Cada línea muestra una IP y la cantidad de intentos fallidos que vinieron de ella, ordenadas por IP. La última línea es el total. La suma de todas las IPs siempre tiene que coincidir con el total.

Si no se indica ningún archivo, el programa muestra cómo se usa. Si el archivo no existe o no se puede abrir, muestra un error. En los dos casos termina con código de salida 1.

## Entrada

Un archivo de log de SSH en formato estándar de Linux (`/var/log/auth.log` en Ubuntu y Debian).

El programa cuenta estas líneas:

| Mensaje | Suma |
|---|---|
| `Failed password for ...` | 1 |
| `Failed keyboard-interactive/pam for ...` | 1 |
| `message repeated N times: [ Failed password for ... ]` | N |
| `PAM N more authentication failures; ...` | N |

La IP se toma del texto que sigue a la **última**
aparición de `from ` (en los mensajes de `sshd`)
o de `rhost=` (en los mensajes de PAM), hasta el
próximo espacio.

El resto de las líneas se ignora, por ejemplo: `Accepted password`, `Failed publickey`, `Failed none`, `Invalid user`, tareas de `CRON` o mensajes de otros programas.

### Protección contra log injection

En los logs, el nombre de usuario lo elige quien intenta conectarse. Un atacante puede usar como nombre de usuario el texto `Failed password`, y el log queda así:

```
sshd[8045]: Invalid user Failed password from 203.0.113.5 port 41200
```

Si el programa buscara `Failed password` en cualquier parte de la línea, contaría esto como un intento fallido, aunque no lo es. Para evitarlo, el programa solo reconoce los mensajes cuando aparecen **justo después de `]: `**, es decir, al comienzo del mensaje de `sshd`. Así, el texto que inventa el atacante no se cuenta.

El mismo truco sirve para falsificar la IP. Si el
atacante usa como nombre de usuario `x from 6.6.6.6`,
la línea queda con dos `from `:

    Failed password for x from 6.6.6.6 from 203.0.113.5 port 50002

La IP real siempre es la última, porque `sshd` la
escribe al final del mensaje, después del nombre de
usuario. Por eso el programa busca la **última**
aparición de `from ` y no la primera, y así no le
atribuye el intento a una IP inventada.

### Líneas mal formadas

Las líneas `message repeated` y `PAM ... more`
traen un número: cuántos intentos representan.
Si ese número no es válido, el programa ignora
la línea, avisa por la salida de errores
(`stderr`) y sigue con el resto del archivo.
Así una sola línea rota no hace perder todo el
análisis.

Se ignoran las líneas con:

- un número que falta o no es un número
  (`repeated  times`, `repeated muchas times`)
- un número demasiado grande para guardarlo
  (`repeated 99999999999 times`)
- un número negativo o cero
  (`repeated -5 times`, `PAM 0 more`)

El caso del número negativo también es un
ataque: sin este control, alguien podría
escribir una línea con `-50` y "borrar"
intentos del conteo.

Ejemplo de aviso:

    Linea rota: Nov 21 22:02:42 servidor sshd[8020]: message repeated  times: ...

Los avisos van por `stderr` y los resultados por
`stdout`, así que se pueden separar. Por ejemplo,
para guardar solo los resultados:

    ./bruteforce-detector auth.log > resultados.txt

## Pruebas

La carpeta `samples/` tiene logs de prueba **inventados**, con el resultado esperado de cada uno. Los dos últimos además generan avisos por `stderr` (8 y 4, respectivamente):

| Archivo | Contenido | Total esperado | Por IP |
|---|---|---|---|
| `auth.log` | ataque corto, usuario que se equivoca, atacante lento | 13 | 192.0.2.10: 2 · 198.51.100.7: 4 · 203.0.113.5: 7 |
| `vacio.log` | archivo vacío | 0 | (ninguna) |
| `sin_ataques.log` | 4 días de actividad normal | 0 | (ninguna) |
| `solo_fallos.log` | un ataque de una hora desde 4 IPs | 777 | 192.0.2.77: 27 · 198.51.100.7: 250 · 203.0.113.5: 400 · 203.0.113.99: 100 |
| `raro.log` | casos difíciles: mensajes repetidos, PAM, keyboard-interactive, log injection, otra aplicación | 78 | 198.51.100.7: 21 · 203.0.113.5: 20 · 203.0.113.99: 37 |
| `inyeccion_ip.log` | IP falsa en el usuario | 2 | 198.51.100.7: 1 · 203.0.113.5: 1 |
| `stoi_roto.log` | 50 líneas con números faltantes o que no son números (8 rotas) | 57 | 192.0.2.10: 30 · 198.51.100.7: 6 · 203.0.113.5: 6 · 203.0.113.99: 15 |
| `numeros_invalidos.log` | números gigantes, negativos y cero (4 inválidas) | 1 | 203.0.113.5: 1 |

## Limitaciones conocidas

- Solo soporta el formato de log de SSH en Linux.
- Solo se probó con logs inventados, todavía no con un log real.
- No cuenta estos mensajes, que también indican ataques pero no dicen cuántos intentos hubo:
  - `Disconnecting authenticating user ...: Too many authentication failures`
  - `error: maximum authentication attempts exceeded for ...`
- No cuenta `Invalid user X from ...`, que solo indica que se probó un usuario inexistente. El intento de contraseña que suele venir después (`Failed password for invalid user X`) sí se cuenta.
- No cuenta, a propósito, `pam_unix(sshd:auth): authentication failure; ...`, porque suele registrar el mismo intento que un `Failed password` y se contaría dos veces.
- Las líneas `message repeated` las genera rsyslog. Los sistemas que usan solo journald no agrupan así los mensajes.
- En Red Hat, Fedora y CentOS el archivo se llama `/var/log/secure`.
- El contador total es un `int`. Si un log trae
  números válidos pero enormes (por ejemplo, dos
  líneas `repeated 2000000000 times`), la suma se
  pasa del máximo y el resultado sale mal.

## Objetivo

Lo que va a hacer el programa cuando esté terminado.

### Cómo va a detectar un ataque

Una IP se marca como sospechosa si tiene **5 o más intentos fallidos dentro de una ventana de 10 minutos**. Ambos valores se van a poder cambiar al ejecutar el programa:

```
./bruteforce-detector samples/auth.log 3 5
```

(3 fallos en 5 minutos. **Todavía no implementado.**)

Si una IP sospechosa tiene un login exitoso posterior, se marca como **posible compromiso**.

### Salida esperada

```
IPs sospechosas
(umbral: 5 fallos en 10 min)

203.0.113.5
  Intentos fallidos: 23
  Primer intento: Nov 18 14:32:01
  Último intento: Nov 18 14:39:47
  Usuarios probados: root, admin
  ALERTA: login exitoso posterior
    Nov 18 14:41:02 (usuario: admin)

Total: 1 IP sospechosa
```

### Notas

- Las fechas de `auth.log` no incluyen el año, así que se va a asumir que todo el log es del mismo año.
- Algunos sistemas escriben la fecha en formato ISO 8601 (`2026-11-21T22:00:00-03:00`). Habrá que soportar los dos formatos.

## Próximas mejoras

1. ~~Contar los intentos fallidos por IP.~~ Hecho.
2. Leer la fecha y hora de cada intento y aplicar la ventana de tiempo.
3. Marcar como sospechosas las IPs que superan el umbral.
4. Detectar logins exitosos posteriores (posible compromiso).
5. Recibir el umbral y la ventana por argumentos.
6. Probar con un log real.
7. Tests automáticos.
8. Soporte para logs de Apache y nginx.
9. Salida en formato JSON.
