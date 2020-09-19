#!/usr/bin/evn python

import time
import struct

import matplotlib.pyplot as plt

# Hardware Setup
vref = 3.283
adcmax = 16.0*4095.0
adcoffset = 22.0
sample_per_s = 139.688e3 / 16.0
v2i = 100e-3				# 100mA / V
k = vref * v2i / adcmax


def trigger(data, i_start=0.01, tstart=0.002, i_stop=0.0005, tstop=0.005):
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


class Parser(object):
	datastruct = struct.Struct('<30H')
	def __init__(self, fpath):
		"""c'tor"""
		self.fpath = fpath

	def __iter__(self):
		"""(enumerator, value) tuple"""
		for data in self.itervalues():
			for value in data:
				yield value

	def __len__(self):
		n = 0
		with open(self.fpath, 'rb') as f:
			c = True
			last = None
			while c != '':
				c = f.read(1)
				if c == last and c == '\xFF':
					values = f.read(self.datastruct.size)
					if len(values) != self.datastruct.size: break
					if '\xFF\xFF' in values:
						#~ print 'frame error'
						continue
					last = None
					n += self.datastruct.size
				else:
					last = c


	def itervalues(self):
		"""Iterating over file of measurment values"""
		with open(self.fpath, 'rb') as f:
			c = True
			last = None
			while c != '':
				c = f.read(1)
				if c == last and c == '\xFF':
					values = f.read(self.datastruct.size)
					if len(values) != self.datastruct.size: break
					if '\xFF\xFF' in values:
						print 'frame error'
						continue

					yield ( k * (float(v) - adcoffset) for v in self.datastruct.unpack( values ) )
					last = None
				else:
					last = c


def plot(title, data):
	# plot
	plt.title(title)
	plt.plot([float(i)/sample_per_s for i in xrange(len(data))], data)
	plt.ylabel('Current [A]')
	plt.xlabel('Time [s]')
	plt.show()


def main():
	#~ for fpath in ('berechtigt.bin', 'unberechtigt.bin'):
	for fpath in ('read.bin',):
		# parse file
		data = Parser(fpath)
		# show all
		plot(fpath, list(data))

		# filter activity
		for t0, filtdata in trigger(data):
			Q = sum(filtdata) / sample_per_s
			duration = len(filtdata) / sample_per_s
			print 'evt={:.1f}s t={:f}s Q={:f} As'.format(t0, duration, Q)
			plot(fpath, filtdata)


if __name__ == "__main__":
	main()
