/*
 *  Tracker Library v0.0
 *
 *  Created on: 13 mars 2016
 *  Updated on: 18 juillet 2016
 *      by Gilles Monzat de Saint Julien (GMSJ)
 *
 *      This program is free software; you can redistribute it and/or modify
 *      it under the terms of the GNU General Public License as published by
 *      the Free Software Foundation; either version 2 of the License, or
 *      (at your option) any later version.
 *
 *      This program is distributed in the hope that it will be useful,
 *      but WITHOUT ANY WARRANTY; without even the implied warranty of
 *      MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *      GNU General Public License for more details.
 *
 *      You should have received a copy of the GNU General Public License
 *      along with this program; if not, write to the Free Software
 *      Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 *      MA 02110-1301, USA.
 */

/*
 * 	TRACKER PROTOCOL
 *		GENERAL DEFINITIONS
 *			SOM ( START OF MESSAGE ) 	:  ASCII CHAR '#'
 *			EOM ( END OF MESSAGE ) 	 	:  ASCII CHAR '@'
 *			VALUE_SEPARATOR				:  ASCII CHAR ','
 *			ATTRIBUTES_SEPARATOR		:  ASCII CHAR '.'
 *			TARGET_NAME_SEPARATOR		:  ASCII CHAR '$'
 *			MULTI_ATTRIBUTE_SEPARATOR	:  ASCII CHAR ':'
 *			ATT_TYPE_SEPARATOR			:  ASCII CHAR '%'
 *			TARGET_NAME_SEPARATOR		:  ASCII CHAR '$'
 *
 * 		HOST TO TARGET MESSAGES:
 *
 * 			1) DISCOVERY REQUEST MESSAGE
 *
 * 				<SOM><DISCOVERY><EOM>
 *
 * 			2) UPDATE MESSAGE
 *
 * 				<SOM><UPDATE><target id><attribute id><VALUE_SEPARATOR><attribute value>
 *				   [ATTRIBUTES_SEPARATOR<attribute id><VALUE_SEPARATOR><attribute value>]*
 *				<EOM>
 *
 * 				target id	 			::= 1 char, correspond to the target id (without the name) given in the discovery message.
 * 				attribute id 			::= multi char, correspond to the position of the attribute in the discovery message, starting at id = 0.
 * 				attribute value			::= value in ascii (every char in [0-9], space allowed).
 *
 *
 * 		TARGET TO HOST
 *
 * 			1) DISCOVERY MESSAGE
 *
 * 				<SOM><DISCOVERY><target id><target name><TARGET_NAME_SEPARATOR>[< TIMETAG_SEPARATOR > <time tag>]<attributes><EOM>
 *
 * 				target id				::= 1 char in range {0-9}.  THIS VERSION (MONO TARGET) : fixed to zero
 * 				target name				::= ascii chars, immediatly following the target id
 * 				attributes				::= < attribute > | < multiAttribute > [ ATTRIBUTES_SEPARATOR < attributes > ]
 * 				multiAttribute      	::= < multiAttribute name > MULTI_ATTRIBUTE_SEPARATOR < attribute > [ MULTI_ATTRIBUTE_SEPARATOR < attribute > ]
 * 				attribute      	    	::= < Attribute name > [ < attributeType > ] VALUE_SEPARATOR < value >
 * 				attributeType         	::= %[B|I|S|C|R|W]*
 *
 * 			2) UPDATE MESSAGE
 *
 * 				<SOM><UPDATE><target id><attribute id><VALUE_SEPARATOR><attribute value><EOM>
 * 				target id	 			::= 1 char, correspond to the target id (without the name) given in the discovery message.
 * 				attribute id 			::= multi char, correspond to the position of the attribute in the discovery message, starting at id = 0.
 * 				attribute value			::= value in ascii (every char in [0-9], space allowed).
 *
 *
 *  */

#ifndef TARGETTRACKER_H_
#define TARGETTRACKER_H_

#include "Tracker.h"
#include "TrackerIncludes.h"
#include "TargetAttribute.h"

//---------------------------------------------------------------------------
//                              Tracker class ( Common )
//---------------------------------------------------------------------------
class _TargetTracker
{
private:
	// Constructor private. non-copyable, non-assignable.
	_TargetTracker ( Tracker & ) ;
	_TargetTracker & operator = ( const Tracker & ) ;
public:
	// Create the tracker (singleton)
	_TargetTracker ( const char * targetName , bool timeTagging )
{
		Tracker & tracker = Tracker::getTracker () ;
		tracker.setName 		( targetName ) ;
		tracker.setTimeTagging 	( timeTagging ) ;
}

	virtual ~_TargetTracker () {}

	virtual bool process 		( void ) 					{ return Tracker::getTracker ().process () ; 				}
	void 		 setTimeTagging ( const bool timeTagging )  { Tracker::getTracker ().setTimeTagging ( timeTagging ) ; 	}
	void  		 print 			( const char * data )		{ Tracker::getTracker ().print ( data ) ;					}
	void  		 println 		( const char * data )		{ Tracker::getTracker ().println ( data ) ;					}
} ;
#if BOARD_TYPE == ESP_8266
//---------------------------------------------------------------------------
//                              ESP Tracker class
//---------------------------------------------------------------------------
class TargetTracker : public _TargetTracker
{
private:

	WifiSetup wifi ;

	TrackerSerialComm 	serialComm ;
	TrackerUdpComm  	udpComm ;
	TrackerTcpComm  	tcpComm ;

	// Constructor private. non-copyable, non-assignable.
	TargetTracker ( Tracker & ) ;
	TargetTracker & operator = ( const Tracker & ) ;

	bool beginUdp ( const int localUdpPort ) {
		udpComm.setConfig ( localUdpPort ) ;
		Tracker::getTracker ().setCommunicationMedia1 ( & udpComm ) ;
		return Tracker::getTracker ().begin () ;
	}
	bool beginTcp ( const int localTcpPort ) {
		tcpComm.setConfig ( localTcpPort ) ;
		Tracker::getTracker ().setCommunicationMedia1 ( & tcpComm ) ;
		return Tracker::getTracker ().begin () ;
	}
	bool beginUdpAndTcp ( const int localUdpPort , const int localTcpPort ) {
		udpComm.setConfig ( localUdpPort ) ;
		Tracker::getTracker ().setCommunicationMedia1 ( & udpComm ) ;
		tcpComm.setConfig ( localTcpPort ) ;
		Tracker::getTracker ().setCommunicationMedia2 ( & tcpComm ) ;
		return Tracker::getTracker ().begin () ;
	}
	void beginWifi ( const char * ssid , const char * password , bool accessPoint , const char * ip = NULL ) {
		wifi.connect ( ssid , password , accessPoint , ip ) ;
		delay ( 500 ) ;
	}
	bool beginTelnet ( const uint32_t serialLineRate , const uint32_t localPort ) {
		#if   TELNET_PROTOCOLE_TYPE == _UDP
			TrackerComplement * trackerTelnet = new TrackerUdpTelnet () ;
		#else
			TrackerComplement * trackerTelnet = new TrackerTcpTelnet () ;
		#endif
		Tracker::getTracker ().setComplement ( trackerTelnet ) ;
		trackerTelnet->begin ( serialLineRate , localPort ) ;
		return true ;
	}

public:

	TargetTracker ( const char * targetName , bool timeTagging = true ) : _TargetTracker ( targetName , timeTagging = true ) {}
	virtual ~TargetTracker () {}

	// Option 1: Start Tracker on ftdi line only
	bool begin ( const int ftdiLineRate ) {
		serialComm.setConfig ( ftdiLineRate ) ;
		Tracker::getTracker ().setCommunicationMedia1 ( & serialComm ) ;
		return Tracker::getTracker ().begin () ;
	}
	// Option 2: (for ESP only) Start Tracker wifi with udp only, tcp only or udp & tcp tracker connection plus optionnal telnet connection (on UDP or TCP by #define)
	bool begin ( const char * ssid , const char * password , bool accessPoint , const char * ip,
				 const int localUdpPort , const int localTcpPort,
				 const uint32_t serialLineRate , const uint32_t localTelnetPort ) {
		bool status = false ;
		beginWifi ( ssid , password , accessPoint , ip ) ;

		if ( ( localUdpPort != 0 ) && ( localTcpPort != 0 ) ) {
			status = beginUdpAndTcp ( localUdpPort , localTcpPort ) ;
		}
		else if ( localUdpPort != 0 ) {
			status = beginUdp ( localUdpPort ) ;
		}
		else if ( localTcpPort != 0 ) {
			status = beginTcp ( localTcpPort ) ;
		}
		if ( localTelnetPort != 0 ) {
			beginTelnet ( serialLineRate , localTelnetPort ) ;
		}
		return status ;
	}
} ;
#elif BOARD_TYPE == STM_32
//---------------------------------------------------------------------------
//                              STM_32 Tracker class
//---------------------------------------------------------------------------
class TargetTracker : public _TargetTracker
{
private:

	TrackerSerialComm 	uartComm1 ;
	TrackerSerialComm 	uartComm2 ;

	// Constructor private. non-copyable, non-assignable.
	TargetTracker ( Tracker & ) ;
	TargetTracker & operator = ( const Tracker & ) ;

public:

	TargetTracker ( const char * targetName , bool timeTagging = true ) : _TargetTracker ( targetName , timeTagging = true ) {}
	virtual ~TargetTracker () {}

	// Start Tracker on one or two UART
	bool begin ( const int uart1Number , const int uart2Number = 0 ) {
		if ( uart1Number != 0 ) {
			uartComm1.setConfig ( uart1Number ) ;
			Tracker::getTracker ().setCommunicationMedia1 ( & uartComm1 ) ;
		}
		if ( uart2Number != 0 ) {
			uartComm2.setConfig ( uart2Number ) ;
			Tracker::getTracker ().setCommunicationMedia2 ( & uartComm2 ) ;
		}
		return Tracker::getTracker ().begin () ;
	}
} ;
#elif BOARD_TYPE == UNO
//---------------------------------------------------------------------------
//                              UNO Tracker class
//---------------------------------------------------------------------------
class TargetTracker : public _TargetTracker
{
private:

	TrackerSerialComm 	serialComm ;

	// Constructor private. non-copyable, non-assignable.
	TargetTracker ( Tracker & ) ;
	TargetTracker & operator = ( const Tracker & ) ;

public:

	TargetTracker ( const char * targetName , bool timeTagging = true ) : _TargetTracker ( targetName , timeTagging = true ) {}
	virtual ~TargetTracker () {}

	// Start Tracker
	bool begin ( const int serialLineRate ) {
		serialComm.setConfig ( serialLineRate ) ;
		Tracker::getTracker ().setCommunicationMedia1 ( & serialComm ) ;
		return Tracker::getTracker ().begin () ;
	}
} ;
#endif /* BOARD_TYPE */

#endif /* TARGETTRACKER_H_ */

