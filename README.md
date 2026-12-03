🛰️ Sistema Embebido para Medición de Variables Ambientales con Comunicación Satelital

Este repositorio contiene el firmware, los esquemáticos y los archivos de diseño del proyecto de grado titulado: "Implementación de un sistema embebido electrónico para la medición y visualización de variables ambientales a diferentes altitudes empleando comunicación satelital", desarrollado por Adrian Ballesteros y Luis Mendoza para la Universidad Popular del Cesar.

📝 Descripción del Proyecto
El sistema consiste en un nodo de adquisición de datos diseñado para operar en zonas remotas sin cobertura celular o WiFi (como las capas bajas de la atmósfera para aplicaciones UAV). Utiliza un microcontrolador ESP32 y un sensor ambiental BME280 para medir temperatura, humedad, presión y altitud relativa. Los datos, junto con las coordenadas GPS, son transmitidos vía comunicación satelital NTN (Red Skylo) utilizando el kit Notecard + Starnote de Blues, y visualizados en la nube mediante Notehub y Ubidots.

🛠️ Tecnologías y Hardware Utilizado
Microcontrolador: ESP32 (Arduino IDE)

Sensor: BME280 (I2C) para temperatura, humedad y presión.

Comunicación Satelital: Notecard + Starnote (Red NTN Skylo).

Plataformas Cloud: Notehub (Backend IoT) y Ubidots (Visualización de dashboards).

Alimentación: Batería LiPo con módulo de carga TP4056.

🗂️ Estructura del Repositorio
El repositorio está organizado de la siguiente manera:

📂 /Codigos: Esta carpeta contilos los archivos de los codigos.

📄 /codigo_sincronizacion_plantilla: Contiene el sketch de Arduino que configura el transporte WiFi y crea la plantilla pru.qo en Notehub.

📄 /codigo_adquisicion_envio_satelital: Contiene el sketch principal que calibra el altímetro, lee los sensores, obtiene el GPS y transmite los datos por satélite.

📂 /PCB: Esta carpeta contiene el archivo <.pdsprj> del diseño esquemático electrónico y el diseño PCB en Proteus.

📂 /material audiovisual: Esta carpeta contiene el material fotográfico y audiovisual de la prueba en campo.



📊 Resultados y Visualización
Los datos son enviados en formato JSON compacto con la siguiente estructura:
{"lat": 10.XXXX, "lon": -73.XXXX, "alt": XX.XX, "temp": XX.XX, "hum": XX.XX, "pres": XXXX.XX}

Una vez recibidos en Notehub, los datos se enrutan a Ubidots donde se grafican en tiempo real a través de un dashboard personalizado con indicadores de variables ambientales y un mapa de geolocalización.

👥 Autores
Adrian Esteban Ballesteros Pacheco - Estudiante de Ingeniería Electrónica

Luis Alberto Mendoza Vanegas - Estudiante de Ingeniería Electrónica

Director del Proyecto: PhD Juan Manuel Vilardy Ortiz
Codirector del proyecto: MsC RonnyJavier Lopez Hernandez  
Institución: Universidad Popular del Cesar - Facultad de Ingenierías y Tecnológicas
Año: 2026

Este repositorio fue creado como parte de los entregables del proyecto de grado para optar al título de Ingeniero Electrónico.
