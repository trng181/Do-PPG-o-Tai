#include <stdio.h>
#include <inttypes.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include "driver/i2c.h"
#include "driver/i2c_types.h"
#include "max30102.h"

//Cau hinh chan cho MAX30102
#define I2C_SDA_GPIO_1 21
#define I2C_SCL_GPIO_1 22
#define I2C_PORT_1     I2C_NUM_0
#define I2C_SDA_GPIO_2 25
#define I2C_SCL_GPIO_2 26
#define I2C_PORT_2     I2C_NUM_1
#define powerLed      UINT8_C(0x1F) //Cuong do led, tieu thu 6.4mA
#define sampleAverage 4
#define ledMode       2
#define sampleRate    500 //Tan so lay mau cao thi kich thuoc BUFFER_SIZE cung phai thay doi de co thoi gian thuat toan xu ly cac mau
#define pulseWidth    411 //Xung cang rong, dai thu duoc cang nhieu (18 bit)
#define adcRange      16384 //14 bit ADC tieu thu 65.2pA moi LSB

/**** MAX30102 ****/
i2c_dev_t dev1,dev2;  
struct max30102_record record1,record2;
unsigned long red1, ir1,red2,ir2;
TaskHandle_t readMAXTask_handle = NULL;

static const char *TAG = "MAX30102";

esp_err_t max30102_configure(void){ //Ham cau hinh cam bien
    memset(&dev1, 0, sizeof(i2c_dev_t));//Gan lai dev da khai bao o tren ve gia tri 0
    ESP_ERROR_CHECK(max30102_initDesc(&dev1, I2C_PORT_1, I2C_SDA_GPIO_1, I2C_SCL_GPIO_1));//Cau hinh chan cho cam bien 1 dong thoi ktra loi
    if(max30102_readPartID(&dev1) == ESP_OK) {//Kiem tra xem cam bien 1 co dung la max30102 ko
      ESP_LOGI(TAG, "Found MAX30102_1!");
    }
    else {
      ESP_LOGE(TAG, "Not found MAX30102_1");
    }
    ESP_ERROR_CHECK(max30102_init(powerLed, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange, &record1, &dev1));//Cau hinh cac thong so cho cam bien 1 dong thoi kiem tra loi
    max30102_clearFIFO(&dev1);//Xoa bo nho FIFO cu
    memset(&dev2, 0, sizeof(i2c_dev_t));//Tuong tu voi cam bien 2
    ESP_ERROR_CHECK(max30102_initDesc(&dev2, I2C_PORT_2, I2C_SDA_GPIO_2, I2C_SCL_GPIO_2));
    if(max30102_readPartID(&dev2) == ESP_OK) {
      ESP_LOGI(TAG, "Found MAX30102_2!");
    }
    else {
      ESP_LOGE(TAG, "Not found MAX30102_2");
    }
    ESP_ERROR_CHECK(max30102_init(powerLed, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange, &record2, &dev2));
    max30102_clearFIFO(&dev2);
    
    return ESP_OK;//Tra ve neu cac buoc thiet lap ko gap loi
}

void readMAX30102_task(void *pvParameter){//Ham doc gia tri thu duoc
    ESP_LOGI(TAG, "Bat dau doc cam bien MAX30102");
  
    while(1){
        vTaskDelay(1);//Cach nhau 1ms de tranh tran bo nho
        max30102_check(&record1, &dev1); //Check the sensor, read up to 3 samples
        max30102_check(&record2, &dev2);
        while (max30102_available(&record1)||max30102_available(&record2)){//Neu con mau chua doc trong 1 trong 2 cam bien thi in ra cac gia tri red va ir
            red1 = max30102_getFIFORed(&record1);
            ir1 = max30102_getFIFOIR(&record1);
            red2 = max30102_getFIFORed(&record2);
            ir2 = max30102_getFIFOIR(&record2);
            printf("%ld,%ld,%ld,%ld\n", red1, ir1, red2, ir2);
            max30102_nextSample(&record1);//Chuyen sang mau tiep theo
            max30102_nextSample(&record2);
        }
    }
}

void app_main(void){
    ESP_ERROR_CHECK(i2cdev_init()); //Khoi tao giao tiep i2c
    if(max30102_configure() != ESP_OK){
        ESP_LOGE(pcTaskGetName(NULL), "Khoi tao cam bien khong thanh cong, loi I2C...");
    }else ESP_LOGI(pcTaskGetName(NULL), "Khoi tao cam bien thanh cong !");
    
    xTaskCreatePinnedToCore(readMAX30102_task, "max30102_test", 1024 * 5, &readMAXTask_handle, configMAX_PRIORITIES - 1, NULL, 0);
}