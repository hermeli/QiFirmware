#!/usr/bin/env python

import serial
import datetime, time
import struct
import sys, os
import socket, threading
import bz2, gzip
import signal


FILEFMT = '' # '', '.bz2' or '.gz'

COM_PORT = 'COM140'
if sys.platform == 'linux2':
	# raspbelbeere
	COM_PORT = '/dev/ttyACM0'



class SockServer(threading.Thread):
	HOST = ('', 6666)

	def __init__(self, *args, **kwargs):
		threading.Thread.__init__(self, *args, **kwargs)
		self.daemon = True
		self.text = ''

	def send_message(self, text):
		self.text = text

	def run(self):
		self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
		self.sock.bind(self.HOST)
		self.sock.listen(2)

		while True:
			try:
				#~ print 'wait on connection'
				conn, addr = self.sock.accept()
				#~ print 'connect from', addr
				client = threading.Thread(target=self.client, args=(conn,))
				client.daemon = True
				client.start()
			except Exception as err:
				print err

	def client(self, conn):
		while True:
			time.sleep(1.0)
			try:
				conn.sendall( self.text[:] )
			except Exception as err:
				#~ print err
				conn.close()
				break


usbBoard = serial.Serial(COM_PORT)

# Hardware Setup
linearity = 0.925 				# weiss nicht wieso, aber damit stimmen die Stromwerte erst
vref = 3.298 * linearity
adcmax = 128.0 * 16.0 * 4095.0
adcoffset = 0.0
sample_per_s = 3.5358e3 * 2.0
v2i = 100e-3					# 100mA / V

k = vref * v2i / (adcmax * sample_per_s)


datastruct = struct.Struct('<15I')
q_sum = 0.0
second_sum = 0.0

def sum_up(s):
	"""parse measurment file"""
	global q_sum, second_sum

	ff_cnt = 0
	last_i = 0
	i = 0
	while i < len(s):
		c = s[i]
		i += 1

		if c != '\xFF': ff_cnt = 0
		else:
			ff_cnt += 1
			if ff_cnt == 4:
				ff_cnt = 0

				values = s[i : i + datastruct.size]
				i += datastruct.size
				last_i = i

				if len(values) != datastruct.size:
					break
				if '\xFF\xFF\xFF\xFF' in values:
					# frame error
					continue

				add = sum([ k  * (float(v) - adcoffset) for v in datastruct.unpack( values ) ])
				q_sum += add
				second_sum += add

	return s[last_i:]


def create_filename(ext=''):
	"""create unique filename"""
	n = 0
	while True:
		#~ fname = 'MCIR41.12RA9_{:d}.bin{}'.format(n, ext)
		#~ fname = 'MCIR41.12TBZ_{:d}.bin{}'.format(n, ext)
		#~ fname = 'MCIR41.12TB1_{:d}.bin{}'.format(n, ext)

		#~ fname = 'ACIR41.12RBB_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR41.12TBZ_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR41.12TB1_{:d}.bin{}'.format(n, ext)

		#~ fname = 'ACIR31.22RAJ_Keyd_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR31.24RAB_IniResetKeyd_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR31.24RAB_Keyd_Dev2_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR31.24RAB_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR31.24RAB_IniReset_{:d}.bin{}'.format(n, ext)
		#~ fname = 'ACIR31.12TAX_{:d}.bin{}'.format(n, ext)
		fname = 'ACIR31.26TAY_{:d}.bin{}'.format(n, ext)



		if os.path.exists(fname):
			n += 1
		else:
			#~ return fname

			if fname.endswith('.gz'):
				return gzip.GzipFile(fname, 'wb', compresslevel=3)
			if fname.endswith('.bz2'):
				return bz2.BZ2File(fname, 'wb', buffering=4096*4, compresslevel=3)

			return open(fname, 'wb')


# create tcp socket server
srv = SockServer()
srv.start()

f = create_filename(FILEFMT)

# terminate and interrupt handler
def exit_handler(signal, frame):
	global f
	f.close()

signal.signal(signal.SIGTERM, exit_handler)
signal.signal(signal.SIGINT, exit_handler)


# read in data stream from device
dx = ''
t_update = 0.0

try:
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
				tstr = datetime.datetime(1,1,1).fromtimestamp(now).strftime('%Y-%m-%dT%H:%M:%S')
				text = '\r{}  {:>12.6f} As  {:>12.6f} mA'.format(tstr, q_sum, second_sum*1000.0)
				srv.send_message(text)
				sys.stdout.write(text)
				second_sum = 0.0

		time.sleep(0.01)

finally:
	f.close()
