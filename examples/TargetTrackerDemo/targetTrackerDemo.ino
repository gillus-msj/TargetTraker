#include <TargetTracker.h>

// Define the TargetTracker
TargetTracker tracker( "Tracker Demo", 20 , true );

// Loopback: une entree recopiée sur l'echo
TT_int16 entree( "entree", "Loopback" ) ;
TT_int16 echo( "echo", "Loopback" ) ;

void entreeChanged  () { 
	echo.set ( entree.get() ) ;
}

// RoundTrip: une entree recopiée sur l'echo
TT_int16 pingPong ( "pingpong", "Loopback" ) ;

void pingPongChanged  () {
	pingPong.set ( pingPong.get() + 1 ) ;
}

// Led : une commande qui permet de controler l'allumage de led
int ledPin = 11 ;
TT_bool  cmdLed( "cmdLed", "Led"  ) ;

void cmdLedChanged  () { 
	digitalWrite( ledPin, cmdLed.get() ) ;
}

// Potar : une commande qui permet de lire la valeur d'un potar
int potarPin = 13 ;
TT_bool  cmdPotar( "cmdPotar", "Potar"  ) ;
TT_int10 potar( "potar", "Potar" ) ;

void cmdPotarChanged  () { 
	( cmdPotar.get() == true ) ? Serial.println ( "Lecture potentiometre activée" )
							   : Serial.println ( "Lecture potentiometre desactivée" ) ;
}	

// Compteur : une commande qui permet de demarrer/arreter un compteur
TT_bool  cmdCompteur( "cmdCompteur", "Counter" ) ;
TT_int10 compteur( "compteur", "Counter" ) ;

// Signaux en sortie : sinus
TT_bool  cmdSinWave( "cmdSinWave", "Waves" ) ;
TT_int16  sinWave( "sinWave", "Waves" ) ;

int getSinValue() {
  static double x = 0 ;
  double sinValue = sin ( x * PI / 180.0 ) * INT_MAX ;
  x = ( x > 360 ) ? 0 : x + 1 ;
  return (int) sinValue ;
}

// Signaux en sortie : cosinus
TT_bool  cmdCosWave( "cmdCosWave", "Waves" ) ;
TT_int16 cosWave( "cosWave", "Waves" ) ;

int getCosValue() {
  static double x = 0 ;
  double cosValue = cos ( x * PI / 180.0 ) * INT_MAX ;
  x = ( x > 360 ) ? 0 : x + 1 ;
  return (int) cosValue ;
}

// Opération mémoire: demande de lecture de la RAM dispo, demande d'allocation d'un nombre d'octet
TT_bool  getRamAvail( "getRamAvail", "Memory" ) ;
TT_int16 ramAvailable( "ramAvailable", "Memory" ) ;
TT_int8 allocRam( "allocRam", "Memory" ) ;

int getFreeRam() {
  extern int __heap_start, *__brkval; 
  int v; 
  return (int) &v - (__brkval == 0 ? (int) &__heap_start : (int) __brkval); 
}
void getRamAvailChanged  () { 
	ramAvailable.set( getFreeRam() ) ;
}
void allocRamChanged  () { 
	char* mem = new char[ allocRam.get() ]  ;

	// Just to remove compile time warnings
	char c = mem [ 0 ]  ;
	mem [ 0 ] = c ;
}
	
void setup()
{
	Serial.begin( 115200 ) ;
	Serial.println( "======= TargetTracker DEMO PROGRAM =======" ) ;


	echo.setReadOnly( false ) ;
	tracker.add( pingPong, pingPongChanged ) ;

	tracker.add( entree, entreeChanged ) ;
	echo.setReadOnly( true ) ;
	tracker.add( echo ) ;
	
	tracker.add( cmdLed, cmdLedChanged ) ;

	tracker.add( cmdPotar, cmdPotarChanged ) ;
	potar.setReadOnly( true ) ;
	tracker.add( potar ) ;
	
	tracker.add( cmdCompteur ) ;
	tracker.add( compteur ) ;
    	
    tracker.add( cmdSinWave ) ;
    tracker.add( sinWave ) ;

    tracker.add( cmdCosWave ) ;
    tracker.add( cosWave ) ;

    tracker.add( getRamAvail, getRamAvailChanged ) ;
    tracker.add( ramAvailable ) ;

	ramAvailable.setReadOnly( true ) ;
    tracker.add( allocRam, allocRamChanged ) ;
}

void loop()
{
	while (tracker.process() ) ;
	
	if ( cmdCompteur.get() == true ) compteur.set ( compteur.get() + 1 ) ;
	if ( cmdPotar.get() == true ) potar.set( analogRead( potarPin ) ) ;
 	if ( cmdSinWave.get() == true ) sinWave.set ( getSinValue() ) ;
 	if ( cmdCosWave.get() == true ) cosWave.set ( getCosValue() ) ;
       
	//delay( 10 ) ;
}
