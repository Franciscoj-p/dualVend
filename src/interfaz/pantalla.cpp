#include "pantalla.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pantalla LCD 20x4 I2C en dirección 0x27
static LiquidCrystal_I2C lcd(0x27, 20, 4);

void iniciarPantalla() {
  lcd.init();
  Wire.setWireTimeout(25000, true);
  lcd.backlight();
  lcd.clear();
}

void escribirLinea(uint8_t fila, const char* texto) {
  if (fila < 4 && texto != nullptr && texto[0] != '\0') {
    lcd.setCursor(0, fila);
    lcd.print(texto);
  }
}

void escribirLinea(uint8_t fila, const __FlashStringHelper* texto) {
  if (fila < 4 && texto != nullptr) {
    lcd.setCursor(0, fila);
    lcd.print(texto);
  }
}

void mostrarLineas(const char* l1, const char* l2, const char* l3, const char* l4) {
  lcd.clear();
  escribirLinea(0, l1);
  escribirLinea(1, l2);
  escribirLinea(2, l3);
  escribirLinea(3, l4);
}

void mostrarLineas(const __FlashStringHelper* l1, const __FlashStringHelper* l2,
                   const __FlashStringHelper* l3, const __FlashStringHelper* l4) {
  lcd.clear();
  escribirLinea(0, l1);
  escribirLinea(1, l2);
  escribirLinea(2, l3);
  escribirLinea(3, l4);
}

void limpiarPantalla() {
  lcd.clear();
}

void mostrarMensajeTemporal(const char* l1, const char* l2, unsigned int tiempoMs, const char* l3, const char* l4) {
  mostrarLineas(l1, l2, l3, l4);
  delay(tiempoMs);
}

void mostrarMensajeTemporal(const __FlashStringHelper* l1, const __FlashStringHelper* l2, unsigned int tiempoMs,
                            const __FlashStringHelper* l3, const __FlashStringHelper* l4) {
  mostrarLineas(l1, l2, l3, l4);
  delay(tiempoMs);
}
