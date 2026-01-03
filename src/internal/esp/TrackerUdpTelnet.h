/*
 * TrackerUdpTelnet.h
 *
 *  Created on: 9 avr. 2016
 *      Author: gilles
 */

#ifndef _TRACKER_UDP_TELNET_H_
#define _TRACKER_UDP_TELNET_H_

#include "TrackerSerialComm.h"
#include "TrackerUdpComm.h"
#include "TrackerCommunication.h"
#include "TrackerComplement.h"

#define MAX_TELNET_MSG_LENGTH	   1400
bool testSendPacket = 0 ;

class TrackerUdpTelnet : public TrackerComplement
{
private:
	TrackerSerialComm serial ;
	TrackerUdpComm 		udp ;
	uint8_t 			data [ MAX_TELNET_MSG_LENGTH ] ;
public:
	virtual ~TrackerUdpTelnet () {} ;
	TrackerUdpTelnet () {}

	bool begin ( const uint32_t serialLineRate , const uint32_t localPort ) {
		serial.setConfig ( serialLineRate  	) ;
		serial.begin 	 () ;

		udp.setConfig 	 ( localPort 		) ;
		udp.begin 		 () ;

		return true ;
	}
	void process ( void )
	{
		if ( serial.available () ) {
			udp.send ( data , serial.receive ( data , MAX_TELNET_MSG_LENGTH ) ) ;
		}
		else if ( udp.available () && serial.availableForSend () ) {
			int nb = ( udp.available () < serial.availableForSend () ) ? udp.available () : serial.availableForSend () ;
			serial.send ( data , udp.receive ( data , nb ) ) ;
		}
		else {
			udp.endPacket () ;
		}
		if ( testSendPacket ) {
			udp.sendPacket ( data , MAX_TELNET_MSG_LENGTH ) ;
		}
	}
};
#endif /* _TRACKER_UDP_TELNET_H_ */
