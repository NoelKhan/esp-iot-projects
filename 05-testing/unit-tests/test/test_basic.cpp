/**
 * Unit Testing Example
 * PlatformIO native testing framework
 */

#include <Arduino.h>
#include <unity.h>

// Test functions
int add(int a, int b) { return a + b; }
bool isEven(int n) { return n % 2 == 0; }

void test_addition() {
  TEST_ASSERT_EQUAL(5, add(2, 3));
  TEST_ASSERT_EQUAL(0, add(-5, 5));
}

void test_even_numbers() {
  TEST_ASSERT_TRUE(isEven(4));
  TEST_ASSERT_FALSE(isEven(5));
}

void test_gpio() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  TEST_ASSERT_EQUAL(HIGH, digitalRead(LED_BUILTIN));
}

void setup() {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_addition);
  RUN_TEST(test_even_numbers);
  RUN_TEST(test_gpio);
  UNITY_END();
}

void loop() {
  delay(1000);
}
