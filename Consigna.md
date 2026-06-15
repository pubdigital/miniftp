### Consignas de mejora del codigo

- Utilizar procesos daemon
- Incluir logs del sistema (syslog) en lugar de salida standar (printf)
- Utilizar libreria syslog.h para gestionar los logs


### Mensajes de un proceso daemon
#### ¿Donde van los mensajes?
Los mensajes van al directorio /var/log/syslog.
Par eso, debemos comunicarnos con el daemon de syslog utilizando la libreria syslog.h
