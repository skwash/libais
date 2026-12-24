"""Tests for decoding 8:1:24, extended ship static and voyage data."""

import unittest

import ais


class Ais8_1_24Test(unittest.TestCase):

  def testNextPorts(self):
    msg = ais.decode(
        '81mg=5@0F050ubaQ7abaW<QQPT0V00000000000000000000000000000000', 0)
    self.assertEqual((msg['dac'], msg['fi']), (1, 24))
    self.assertEqual(msg['last_port'], 'USBOS')
    self.assertEqual(msg['port_list'], ['USNYC', 'CAHAL'])


if __name__ == '__main__':
  unittest.main()
