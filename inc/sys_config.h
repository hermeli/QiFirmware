

typedef struct {
  uint16_t id;
  uint16_t range_switch;
  float sample_freq;
  float low_range_amp[2];
  float low_range_adc[2];
  float high_range_amp[2];
  float high_range_adc[2];
 
  float    adc_zero_offset;    
  uint32_t adc_zero_offset_stabilization;
  uint32_t adc_zero_offset_samples;
  
} sys_config_t;


extern const sys_config_t sys_config;
extern float sc_adc_zero_offset;

void eeprom_write_f(const volatile uint32_t *eeprom, const uint32_t *data, size_t len);