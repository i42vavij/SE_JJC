reto 5, implementación nueva de botón y timers!
===

# Objetivo del reto

+ (Partiendo de lo hecho en la práctica 4)
+ Entráis en el colectivo Coopdevs, y os ponen a trabajar en un nuevo montaje basado en un desarrollo anterior.
+ Os dicen que el programa es mu sencillo, detecta pulsaciones en el botón EINT0 de la placa MCB2300 de desarrollo y estas pulsaciones resetean y cambian el tiempo de disparo de interrupción de un timer. El timer cuando interrumpe debe de incrementar el contador binario.
OS CUENTAN
+ El interruptor EINT0 debe de cambiar de forma cíclica el tiempo de disparo del timer de 1 a 2, a 4 a 8 a 16 y a 32 segundos.
+ Por último, Coopdevs quiere que se lo expliquéis al cliente, Joaquín Cuéllar de la UCO, que no tiene ni idea de sistemas empotrados: como habéis realizado todo el proceso, entorno de trabajo, búsqueda de información, pruebas, tropiezos, y resultado.

# Recordad

## Makefile

Editad el Makefile si añadís más ficheros de código de fuente o los renombrais.

### Para flashear mediante el Makefile:
```
make flash
```

Algunas veces la placa falla en programarse, resetearse, etc. Leed el mensaje de vuelta bien y repetid el comando que haya fallado si es necesario.

y recordad el tipo de programador que tenéis, cambiad los comandos según sea el ulink2 o el jlink, en el Makefile:

(si tenéis el programador Keil ulink 2)
```
$ openocd -f interface/cmsis-dap.cfg -f mcb2300.cfg [...]
```

(si tenéis el programador jlink, el de color negro)
```
$ openocd -f interface/jlink.cfg -f mcb2300.cfg [...]
```

### Para borrar todos los binarios y código objeto:
```
make clean
```

## Dependencias nuevas para esta práctica

Necesitaréis instalar un terminal serie, uno clásico que funciona muy bien es minicom:
```
# emerge --ask minicom
```
```
$ sudo apt install minicom
```

Para conectarnos con minicom, habrá que detectar el puerto usb empleado por el conversor, estar en el grupo dialout de usuarios, y el comando será:
```
minicom -D /dev/ttyUSB0 -b 9600
```
\* /dev/ttyUSB= cambiará según como se mapeé el dispositivo

# Licencia

Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>

Este código está licenciado bajo Apache2, podéis hacer lo que queráis con él, es vuestro.