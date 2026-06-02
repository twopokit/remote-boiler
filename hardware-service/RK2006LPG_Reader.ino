#include <ModbusMaster.h>
#include <SoftwareSerial.h>

// Конфигурация пинов
#define MAX485_RX      8
#define MAX485_TX      9
#define MAX485_RE_DE   2

// Параметры Modbus
#define SLAVE_ID       1
#define MODBUS_BAUD    38400

// Объекты для связи
SoftwareSerial modbusSerial(MAX485_RX, MAX485_TX);
ModbusMaster node;

// Колбэки для управления направлением RS485
void preTransmission() {
  digitalWrite(MAX485_RE_DE, HIGH);
  delay(1); // Небольшая задержка для стабилизации
}

void postTransmission() {
  delay(1); // Задержка перед переключением на прием
  digitalWrite(MAX485_RE_DE, LOW);
}

// Структура для описания параметра
struct ConfigParam {
  uint16_t address;
  const char* name;
};

// Список параметров на основе RK-2006LPG-configuration.txt
// тестовые адреса регистров, пока не знаем точной карты
// TODO: ОБНОВИТЬ АДРЕСА РЕГИСТРОВ 
const ConfigParam params[] = {
  {201, "Язык"},
  {202, "Яркость дисплея"},
  {203, "Приглушение яркости дисплея"},
  {204, "Контраст дисплея"},
  
  {301, "Модуляция вентилятора разжигания"},
  {302, "Мин. обороты вентилятора разжигания"},
  {303, "Макс. обороты вентилятора разжигания"},
  {305, "Обороты вентилятора разжигания"},
  {306, "Обороты вентилятора макс. мощность"},
  {307, "Обороты вентилятора мин. мощность"},
  
  {401, "Время наполнения бункера"},
  {402, "Стартовая доза топлива"},
  {403, "Цикл подачи топлива"},
  {404, "Доза топлива для разжигания"},
  {405, "Доза топлива макс. мощность"},
  {406, "Доза топлива мин. мощность"},
  
  {501, "Детектор пламени"},
  {506, "Время разжигания топлива"},
  {507, "Попытки разжигания"},
  {513, "Время гашения очага"},
  
  {601, "Режим работы чистки"},
  {602, "Время работы чистки"},
  
  {701, "Время включения насоса ЦО"},
  {702, "Периодическое включение насоса"},
  
  {801, "Цепь ГВС"},
  {802, "Гистерезис нагрева ГВС"},
  
  {901, "Мин. температура котла"},
  {902, "Макс. температура котла"},
  {903, "Верхний гистерезис температуры"},
  {906, "Температура перегрева котла"}
};

const int paramsCount = sizeof(params) / sizeof(params[0]);

void setup() {
  // Настройка пина управления RS485
  pinMode(MAX485_RE_DE, OUTPUT);
  digitalWrite(MAX485_RE_DE, LOW); // Режим приема по умолчанию

  // Инициализация Serial для монитора порта (отправка на "сервер")
  Serial.begin(115200);
  while (!Serial) {
    ; // Ожидание подключения (для Leonardo/Micro)
  }

  // Инициализация SoftwareSerial для Modbus
  // Примечание: SoftwareSerial не поддерживает 8N2 напрямую, 
  // используем 8N1, что обычно работает при наличии пауз между кадрами.
  modbusSerial.begin(MODBUS_BAUD);

  // Инициализация ModbusMaster
  node.begin(SLAVE_ID, modbusSerial);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);

  Serial.println("System Initialized. Starting to read parameters...");
}

void loop() {
  Serial.println("--- New Read Cycle ---");

  for (int i = 0; i < paramsCount; i++) {
    uint8_t result;
    uint16_t data;

    // Чтение Holding Register
    result = node.readHoldingRegisters(params[i].address, 1);

    if (result == node.ku8MBSuccess) {
      data = node.getResponseBuffer(0);
      
      // Вывод в формате JSON для удобства парсинга на сервере
      Serial.print("{\"address\": ");
      Serial.print(params[i].address);
      Serial.print(", \"name\": \"");
      Serial.print(params[i].name);
      Serial.print("\", \"value\": ");
      Serial.print(data);
      Serial.println("}");
    } else {
      Serial.print("{\"address\": ");
      Serial.print(params[i].address);
      Serial.print(", \"error\": ");
      Serial.print(result, HEX);
      Serial.println("}");
    }
    
    delay(50); // Небольшая задержка между запросами
  }

  Serial.println("--- Cycle Finished ---");
  delay(10000); // Ожидание 10 секунд перед следующим циклом
}
