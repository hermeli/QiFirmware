
import serial
import time
import struct
import sys
import binascii

COM_PORT = 'COM140'

usbBoard = serial.Serial(COM_PORT, 115200, serial.EIGHTBITS, serial.PARITY_NONE, serial.STOPBITS_ONE)

# Hardware Setup
vref = 3.283
adcmax = 16.0*4095.0
adcoffset = 22.0
sample_per_s = 139.688e3 / 16.0
v2i = 100e-3				# 100mA / V

k = vref * v2i / (adcmax * sample_per_s)

datastruct = struct.Struct('<30H')
q_sum = 0.0
second_sum = 0.0

def sum_up(s):
	"""parse measurment file"""
	global q_sum, second_sum

	last = None
	last_i = 0
	i = 0
	while i < len(s):
		c = s[i]
		i += 1
		if c == last and c == '\xFF':
			values = s[i : i + datastruct.size]
			i += datastruct.size
			if len(values) != datastruct.size:
				break
			if '\xFF\xFF' in values:
				# frame error
				continue

			add = sum([ k  * (float(v) - float(adcoffset)) for v in datastruct.unpack( values ) ])
			q_sum += add
			second_sum += add

			last = None
			last_i = i
		else:
			last = c


	return s[last_i:]


f = open('read.bin', 'wb')
dx = ''
t_update = 0.0
while True:
	n = usbBoard.inWaiting()
	if n:
		data = usbBoard.read(n)
		f.write( data )
		dx += data
		dx = sum_up(dx)

		# show Ladungsverbrauch
		now = time.time()
		if now - t_update >= 1.0:
			t_update = now
			sys.stdout.write('\r{:>12.6f} As     {:>12.6f} A'.format(q_sum, second_sum))
			second_sum = 0.0

	time.sleep(0.01)

