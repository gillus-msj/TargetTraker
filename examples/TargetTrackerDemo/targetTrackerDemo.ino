//#define TRACKER_WIFI

#ifdef TRACKER_WIFI

	#include "TrackerWifi.h"
	const char * ssid 	  = "ORVES-BOX";
	const char * password = "apostatica*2-conmoratum-adanu%-vitentur%";

	unsigned int localPort 		= 2390 ;    // local port to listen on
	unsigned int localProxyPort = 2391 ;    // local port to proxy to/from serial: user must send
											// something to this port before proxy can redirect msg from serial line
	// Define the TargetTracker
	TrackerWifi   tracker 		( "ESP wifi" ) ;

#else

	#include "TrackerSerial.h"
#define INT16_MAX	0xFFFF
	// Define the TargetTracker
	TrackerSerial tracker ( "ESP Serial" ) ;

#endif

void entreeBoolChanged  ( void ) ;
void entreeU8Changed  	( void ) ;
void entree8Changed  	( void ) ;
void entreeU10Changed  	( void ) ;
void entreeU16Changed  	( void ) ;
void entree16Changed  	( void ) ;
void entreeU32Changed  	( void ) ;
void entree32Changed  	( void ) ;
void entreeFloatChanged ( void ) ;
void pingPongChanged 	( void ) ;

// Loopback: une entree recopiée sur l'echo
TT_bool entreeBool	( "entreeBool", "Loopback" , entreeBoolChanged ) ;
TT_bool echoBool   	( "echoBool", "Loopback" ) ;

TT_uint8 entreeU8	( "entreeU8", "Loopback" , entreeU8Changed ) ;
TT_uint8 echoU8   	( "echoU8", "Loopback" ) ;

TT_int8 entree8   	( "entree8", "Loopback" , entree8Changed ) ;
TT_int8 echo8   	( "echo8", "Loopback" ) ;

TT_uint10 entreeU10 ( "entreeU10", "Loopback" , entreeU10Changed ) ;
TT_uint10 echoU10   ( "echoU10", "Loopback" ) ;

TT_uint16 entreeU16 ( "entreeU16", "Loopback" , entreeU16Changed ) ;
TT_uint16 echoU16   ( "echoU16", "Loopback" ) ;

TT_int16 entree16 	( "entree16", "Loopback" , entree16Changed ) ;
TT_int16 echo16   	( "echo16", "Loopback" ) ;

TT_uint32 entreeU32 ( "entreeU32", "Loopback" , entreeU32Changed ) ;
TT_uint32 echoU32   ( "echoU32", "Loopback" ) ;

TT_int32 entree32 	( "entree32", "Loopback" , entree32Changed ) ;
TT_int32 echo32   	( "echo32", "Loopback" ) ;

TT_float entreeFloat ( "entreeFloat", "Loopback" , entreeFloatChanged ) ;
TT_float echoFloat   ( "echoFloat", "Loopback" ) ;

// RoundTrip: une entree recopiée sur l'echo
TT_int16 pingPong ( "pingpong", "Loopback" , pingPongChanged ) ;

// Compteur : une commande qui permet de demarrer/arreter un compteur
TT_bool  cmdCompteur ( "cmdCompteur", "Counter" ) ;
TT_uint10 compteur	 ( "compteur", "Counter" ) ;

// Signaux en sortie : sinus
TT_bool  cmdSinWave ( "cmdSinWave", "Waves" ) ;
TT_int16  sinWave	( "sinWave", "Waves" ) ;

// Signaux en sortie : cosinus
TT_bool  cmdCosWave ( "cmdCosWave", "Waves" ) ;
TT_int16 cosWave	( "cosWave", "Waves" ) ;

void entreeBoolChanged  () {
	echoBool.set ( entreeBool.get() ) ;
}
void entreeU8Changed  () {
	echoU8.set ( entreeU8.get() ) ;
}
void entree8Changed  () {
	echo8.set ( entree8.get() ) ;
}
void entreeU10Changed  () {
	echoU10.set ( entreeU10.get() ) ;
}
void entreeU16Changed  () {
	echoU16.set ( entreeU16.get() ) ;
}
void entree16Changed  () {
	echo16.set ( entree16.get() ) ;
}
void entreeU32Changed  () {
	echoU32.set ( entreeU32.get() ) ;
}
void entree32Changed  () {
	echo32.set ( entree32.get() ) ;
}
void entreeFloatChanged  () {
	echoFloat.set ( entreeFloat.get() ) ;
}
void pingPongChanged  () {
	pingPong.set ( pingPong.get() + 1 ) ;
}
int getSinValue() {
  static double x = 0 ;
  double sinValue = sin ( x * PI / 180.0 ) * INT16_MAX ;
  x = ( x > 360 ) ? 0 : x + 1 ;
  return (int) sinValue ;
}
int getCosValue() {
  static double x = 0 ;
  double cosValue = cos ( x * PI / 180.0 ) * INT16_MAX ;
  x = ( x > 360 ) ? 0 : x + 1 ;
  return (int) cosValue ;
}
void setup()
{
	Serial.begin( 256000 ) ;
	delay ( 500 ) ;

	Serial.println( "======= TargetTracker ESP 8266  =======" ) ;

	echoBool.setReadOnly( true ) ;
	echoU8.setReadOnly( true ) ;
	echo8.setReadOnly( true ) ;
	echoU10.setReadOnly( true ) ;
	echoU16.setReadOnly( true ) ;
	echo16.setReadOnly( true ) ;
	echoU32.setReadOnly( true ) ;
	echo32.setReadOnly( true ) ;
	echoFloat.setReadOnly( true ) ;

#ifdef TRACKER_WIFI
	delay ( 500 ) ;
	tracker.wifiConnection ( ssid , password ) ;
	delay ( 500 ) ;
	tracker.listen ( localPort ) ;
	//tracker.serialUdpProxy ( localProxyPort ) ;	// proxy messages format : @W<length(3 bytes)><length * 1 bytes>
												// anything else is discarded. packet is rerouted when fully received

	Serial.println( "======= TargetTracker ESP 8266 WIFI DEMO PROGRAM =======" ) ;
#else
	Serial.println( "======= TargetTracker ESP 8266 SERIAL DEMO PROGRAM =======" ) ;
#endif

}

void loop()
{
	while ( tracker.process() ) ;

	if ( cmdCompteur.get() == true ) compteur.set ( compteur.get() + 1 ) ;
 	if ( cmdSinWave.get()  == true ) sinWave.set  ( getSinValue() ) ;
 	if ( cmdCosWave.get()  == true ) cosWave.set  ( getCosValue() ) ;
 	delayMicroseconds ( 1000 ) ;
}
