/* Edge Impulse Arduino examples
 * Copyright (c) 2022 EdgeImpulse Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

// Generated Edge Impulse inferencing library
#include <CA3_inferencing.h>
#include <ESP_I2S.h>
I2SClass I2S;

const uint32_t SAMPLE_RATE = 16000U;
const float CONFIDENCE_THRESHOLD = 0.80f;
const int AUDIO_GAIN = 8;

// Structure used to manage the audio inference buffer
typedef struct {
  int16_t *buffer;
  uint8_t buf_ready;
  uint32_t buf_count;
  uint32_t n_samples;
} inference_t;

static inference_t inference;
static const uint32_t sample_buffer_size = 2048;
static signed short sampleBuffer[sample_buffer_size];
static bool debug_nn = false;  // Set this to true to see e.g. features generated from the raw signal
static bool record_status = true;

// Initialise the microphone and start audio capture
void setupSoundDetection() {
  Serial.println("Edge Impulse Inferencing Demo");

  // Configure the onboard microphone's PDM clock and data pins
  I2S.setPinsPdmRx(42, 41);

  // Retry microphone initialisation until successful (system cannot fulfil its purpose without the microphone)
  while (!I2S.begin(I2S_MODE_PDM_RX, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("Failed to initialize I2S!");
    I2S.end();
    delay(1000);
  }
  Serial.println("Microphone initialised successfully");

  // Summary of inferencing settings (from model_metadata.h)
  ei_printf("Inferencing settings:\n");
  ei_printf("\tInterval: ");
  ei_printf_float((float)EI_CLASSIFIER_INTERVAL_MS);
  ei_printf(" ms.\n");
  ei_printf("\tFrame size: %d\n", EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE);
  ei_printf("\tSample length: %d ms.\n", EI_CLASSIFIER_RAW_SAMPLE_COUNT / (SAMPLE_RATE / 1000));
  ei_printf("\tNo. of classes: %d\n", sizeof(ei_classifier_inferencing_categories) / sizeof(ei_classifier_inferencing_categories[0]));

  // Retry audio capture initialisation until successful (system cannot fulfil its purpose without audio capture)
  while (!microphone_inference_start(EI_CLASSIFIER_RAW_SAMPLE_COUNT)) {
    Serial.println("Failed to initialise audio capture. Retrying...");
    delay(1000);
  }
  Serial.println("Audio capture initialised successfully");

  ei_printf("Recording...\n");
}

// Classify captured audio and trigger the corresponding visual symbol
void loopSoundDetection() {
  // Skip classification if a complete audio window is not yet available
  if (!microphone_inference_record()) {
    return;
  }

  signal_t signal;
  signal.total_length = EI_CLASSIFIER_RAW_SAMPLE_COUNT;
  signal.get_data = &microphone_audio_signal_get_data;
  ei_impulse_result_t result = { 0 };

  EI_IMPULSE_ERROR r = run_classifier(&signal, &result, debug_nn);
  if (r != EI_IMPULSE_OK) {
    ei_printf("ERR: Failed to run classifier (%d)\n", r);
    return;
  }

  int pred_index = 0;
  float pred_value = 0;

  // print the predictions
  ei_printf("Predictions ");
  ei_printf("(DSP: %d ms., Classification: %d ms., Anomaly: %d ms.)",
            result.timing.dsp, result.timing.classification, result.timing.anomaly);
  ei_printf(": \n");
  for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
    ei_printf("    %s: ", result.classification[ix].label);
    ei_printf_float(result.classification[ix].value);
    ei_printf("\n");

    if (result.classification[ix].value > pred_value) {
      pred_index = ix;
      pred_value = result.classification[ix].value;
    }
  }


  // Identify the sound with the highest prediction
  const char *predicted_label =
    result.classification[pred_index].label;

  // Only respond to sounds above the confidence threshold
  if (pred_value >= CONFIDENCE_THRESHOLD) {
    if (strcmp(predicted_label, "knock") == 0) {
      Serial.println("DOOR KNOCK DETECTED");
      displayDoor();
    }

    else if (strcmp(predicted_label, "ringtone") == 0) {
      Serial.println("PHONE RINGING DETECTED");
      displayPhone();
    }

    else if (strcmp(predicted_label, "background") == 0) {
      Serial.println("Background noise");
    }
  } else {
    Serial.println("Uncertain prediction");
  }

#if EI_CLASSIFIER_HAS_ANOMALY == 1
  ei_printf("    anomaly score: ");
  ei_printf_float(result.anomaly);
  ei_printf("\n");
#endif
}

// Copy captured audio samples into the inference buffer
static void audio_inference_callback(uint32_t n_bytes) {
  for (int i = 0; i < n_bytes >> 1; i++) {
    inference.buffer[inference.buf_count++] = sampleBuffer[i];
    if (inference.buf_count >= inference.n_samples) {
      inference.buf_count = 0;
      inference.buf_ready = 1;
    }
  }
}

// Continuously capture and amplify microphone samples in a seperate task
static void capture_samples(void *arg) {

  const size_t i2s_bytes_to_read = (uint32_t)arg;
  size_t bytes_read = 0;

  while (record_status) {

    /* read data from I2S - ESP32 Arduino core 3.x (ESP_I2S.h) */
    bytes_read = I2S.readBytes((char *)sampleBuffer, i2s_bytes_to_read);

    if (bytes_read == 0) {
      ei_printf("Error in I2S read\n");
    } else {
      if (bytes_read < i2s_bytes_to_read) {
        ei_printf("Partial I2S read\n");
      }

      // Amplify microphone samples to improve sound detection
      for (size_t x = 0; x < bytes_read / 2; x++) {
        sampleBuffer[x] = (int16_t)(sampleBuffer[x]) * AUDIO_GAIN;
      }

      if (record_status) {
        audio_inference_callback(bytes_read);
      } else {
        break;
      }
    }
  }
  vTaskDelete(NULL);
}

// Allocate the audio buffer and create the audio capture task
static bool microphone_inference_start(uint32_t n_samples) {
  inference.buffer = (int16_t *)malloc(n_samples * sizeof(int16_t));

  if (inference.buffer == NULL) {
    return false;
  }

  inference.buf_count = 0;
  inference.n_samples = n_samples;
  inference.buf_ready = 0;
  ei_sleep(100);

  record_status = true;

  xTaskCreate(capture_samples, "CaptureSamples", 1024 * 32, (void *)sample_buffer_size, 10, NULL);

  return true;
}

// Check whether a complete window of audio samples is available
static bool microphone_inference_record(void) {
  if (inference.buf_ready == 0) {
    return false;
  }

  inference.buf_ready = 0;
  return true;
}

// Convert audio samples into the format required by the classifier
static int microphone_audio_signal_get_data(size_t offset, size_t length, float *out_ptr) {
  numpy::int16_to_float(&inference.buffer[offset], out_ptr, length);

  return 0;
}

#if !defined(EI_CLASSIFIER_SENSOR) || EI_CLASSIFIER_SENSOR != EI_CLASSIFIER_SENSOR_MICROPHONE
#error "Invalid model for current sensor."
#endif