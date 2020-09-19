#!/usr/bin/env python

import time
import struct
import bz2, gzip
import matplotlib.pyplot as plt

# Hardware Setup
linearity    = 0.925					# weiss nicht wieso, aber damit stimmen die Stromwerte erst
vref         = 3.298 * linearity
adcmax       = 128.0 * 16.0 * 4095.0
adcoffset    = 0.0
sample_per_s = 3.5358e3 * 2.0
v2i          = 100e-3                   # 100mA / V
k            = vref * v2i / adcmax


class Parser(object):
	datastruct = struct.Struct('<15I')
	def __init__(self, fpath):
		"""c'tor"""
		self.fpath = fpath

	def __iter__(self):
		"""(enumerator, value) tuple"""
		for data in self.itervalues():
			for value in data:
				yield value

	def _opener(self):
		binopen = open
		if self.fpath.endswith('.bz2'): binopen = bz2.BZ2File
		if self.fpath.endswith('.gz'): binopen = gzip.GzipFile
		return binopen(self.fpath, 'rb')

	def __len__(self):
		""" len() """
		n = 0

		with self._opener() as f:
			c = True
			ff_cnt = 0
			while c != '':
				c = f.read(1)
				if c != '\xFF': ff_cnt = 0
				else:
					ff_cnt += 1
					if ff_cnt == 4:
						ff_cnt = 0
						values = f.read(self.datastruct.size)
						if len(values) != self.datastruct.size: break
						if '\xFF\xFF\xFF\xFF' in values:
							#~ print 'frame error'
							continue
						n += self.datastruct.size


	def itervalues(self):
		"""Iterating over file of measurment values"""
		with self._opener() as f:
			c = True
			ff_cnt = 0
			while c != '':
				c = f.read(1)
				if c != '\xFF': ff_cnt = 0
				else:
					ff_cnt += 1
					if ff_cnt == 4:
						ff_cnt = 0

						values = f.read(self.datastruct.size)
						if len(values) != self.datastruct.size: break
						if '\xFF\xFF\xFF\xFF' in values:
							print 'frame error'
							continue

						yield ( k * (float(v) - adcoffset) for v in self.datastruct.unpack( values ) )



def trigger(data, i_start=0.01, tstart=0.005, i_stop=0.001, tstop=0.005):
	"""find pulses > 0.01A and pulse duration > 2ms

	@return event time, ampere values of event
	"""
	n_start = int(sample_per_s * tstart)
	n_stop = int(sample_per_s * tstop)

	n_end = 0
	d2 = []
	for t, d in enumerate(data):
		if d2:
			if d > i_stop:
				d2.append(d)
				n_end = 0
			else:
				# trigger stop
				if len(d2) > n_start:
					if n_end < n_stop:
						d2.append(d)
						n_end += 1
					else:
						yield t / sample_per_s,  d2[:-n_stop]
						# reset values
						n_end = 0
						d2 = []
				else:
					n_end = 0
					d2 = []

		else:
			if d > i_start:
				# trigger start
				d2.append(d)



def plot(title, data):
	""" plot 2D"""
	plt.title(title)
	plt.plot([float(i)/sample_per_s for i in xrange(len(data))], data)
	plt.ylabel('Current [A]')
	plt.xlabel('Time [s]')
	plt.show()


def main():

	for fpath in ('ACIR31.26TAY_12.bin',): # whitelist
	#~ for fpath in ('ACIR31.26TAY_0.bin',): # whitelist
	#~ for fpath in ('MCIR41.12RA9_1.bin',): # whitelist
	#~ for fpath in ('ACIR41.12RBB_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.24RAB_0.bin',): # whitelist
	#~ for fpath in ('MCIR41.12TBZ_0.bin',): # whitelist
	#~ for fpath in ('MCIR41.12TB1_0.bin',): # whitelist
	#~ for fpath in ('ACIR41.12TB1_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.12TAX_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.12TAY_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.12TAY_2.bin',): # whitelist
	#~ for fpath in ('ACIR41.12TBZ_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.24RAB_IniResetKeyd_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.22RAJ_Keyd_0.bin',): # whitelist
	#~ for fpath in ('ACIR31.24RAB_Keyd_Dev2_0.bin',): # whitelist
		# parse file
		data = Parser(fpath)

		# show all
		plot(fpath, list(data))

		# filter activity
		for t0, filtdata in trigger(data):
			Q = sum(filtdata) / sample_per_s
			duration = len(filtdata) / sample_per_s
			desc = 'evt={:.1f}s t={:f}s Q={:f} As'.format(t0, duration, Q)
			print desc
			plot('{} : {}'.format(fpath, desc), filtdata)


if __name__ == "__main__":
	main()
