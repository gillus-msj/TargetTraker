/*
 * TargetTrackerInternal.h
 *
 *  Created on: 23 juil. 2014
 *      Author: gilles Monzat de Saint Julien
 */

#ifndef TARGETTRACKERINTERNAL_H_
#define TARGETTRACKERINTERNAL_H_

//#define TT_DEBUG

#include "arduino.h"
#include "Stack.h"
#include "DynamicArray.h"
#include <limits.h>

#ifndef CORE_ESP8266_FEATURES_H
#include <avr/wdt.h>	// watchdog, neede for the reset function on arduino, not on esp8266
#endif

//using namespace std;

//---------------------------------------------------------------------------
//                              General
//---------------------------------------------------------------------------
enum NotificationPriority {
	HIGH_PRIORITY,
	LOW_PRIORITY
};
enum TargetAttributeType {
	INT			='I',
	INT_1024	='S',
	INT_256		='C',
	BOOLEAN		='B',
	LONG		='L'
};
#define _EOF						'\0'
#define NO_GROUP					""
#define SOM							'@'
#define EOM							'#'
static const char EOM_STR[2] = { EOM, _EOF};
#define DISCOVERY_MSG				'D'
#define UPDATE_MSG					'U'
#define LINE_RATE_MSG				'S'
#define RESET_MSG					'Z'
#define TARGET_NAME_TERMINATOR		'$'
#define TIMETAG_SEPARATOR			'T'
#define ATTRIBUTE_SEPARATOR			'.'
#define SUB_ATTRIBUTE_SEPARATOR		':'
#define VALUE_SEPARATOR				','
static const char VALUE_SEPARATOR_STR[2] = { VALUE_SEPARATOR, _EOF};
static const char SEPARATORS_STR[4] = { VALUE_SEPARATOR, ATTRIBUTE_SEPARATOR, EOM, _EOF};

#define TYPE_SEPARATOR				'%'
#define ACCES_READ					'R'
#define DECIMAL_BASE				10
#define DISCOVERY_MSG_SIZE  		350
#define UPDATE_MSG_SIZE 			100

#define UINT8_MAX   				255
#define UINT10_MAX 					1023
#define INT16_MAX 					32767
#define UINT_1024_MASK 				0x03FF

#define NOTIFY_MINI_INTERVAL		10

class TargetAttributeInternal;

typedef DynamicArray<TargetAttributeInternal *> AttributesArray ;
typedef DynamicArray< bool > ChangedAttributesArray ;
typedef DynamicArray< char > HostMsgBuffer ;

//---------------------------------------------------------------------------
//                              TargetTrackerInternal
//---------------------------------------------------------------------------
class TargetTrackerInternal {
protected:
	TargetTrackerInternal ( const char * targetName, uint8_t maxNbAttributeInUpdateMsg, bool timeTagging ) ;

	bool process( void ) ;
	void softwareReboot( void ) ;
	
private:
	const char * 			targetName ;
	uint8_t 				nbOfAttributes ;
	uint8_t 				maxNbAttributeInUpdateMsg ;
	AttributesArray 		attributes ;
	ChangedAttributesArray 	changedAttributes ;
	Stack 					modifiedAttributeIdLowPrioStack ;
	Stack 					modifiedAttributeIdHighPrioStack ;
	bool 					attributeListModified ;
	bool 					waitingForSOM ;
	uint8_t  				hostMsgLength ;
	HostMsgBuffer 			hostMsgBuffer ;
	unsigned long 			lastNotifyTime ;
	bool 					timeTagging ;
	unsigned long 			timeTag ;
	
	void sendToHost( uint8_t * buf, int length ) ;
	void notifyHost( void ) ;
	void processHostCommands( void ) ;
	void processHostCommand( void ) ;
	void parseUpdateMessage( char * buf ) ;
	void sendDiscoverMessage( void ) ;
	int getDiscoverMessage( char * buf ) ;
	int parseRateChangeMessage( char * buf ) ;


public:
	// Declare an attribute to the target 
	void add( TargetAttributeInternal & attribute, void (*callback) ( void ) ) ;

	// Called by TargetAttributeInternal to indicates that it has been modified by local user
	void attributeChanged( uint8_t id ) ;
};
//---------------------------------------------------------------------------
//                              TargetAttribute
//---------------------------------------------------------------------------

class TargetAttributeInternal
{
private:

	const char *		 	name ;
	const char *		 	groupName ;
	TargetAttributeType  	type ;
	bool 			 	 	readOnly ;
	NotificationPriority 	priority ;
	void 				 	(*callback) ( void ) ;
	uint8_t 				id ;

public:
	// Constructor used internally to create an attribute group ( name = groupName )
	TargetAttributeInternal ( const char * name )
	{
		this->name	 		 = name ;
		this->groupName	 	 = name ;
		// Default values :
		this->attribute  	 = NULL ;
		this->type			 = INT ;
		this->callback  	 = NULL ;
		this->readOnly  	 = false ;
		this->priority  	 = LOW_PRIORITY ;
		this->attributeValue = 0 ;
		this->id 			 = 0 ;
	}
	
protected:
	int * attribute ;
	int attributeValue ;  // Store the value if no reference is passed
	static TargetTrackerInternal * tracker ;

	TargetAttributeInternal ( int * attribute, const char * name, const char * groupName, TargetAttributeType type  )
	{
		// Init by constructor only :
		this->attribute  	 = attribute ;
		this->name	 		 = name ;
		this->groupName	 	 = groupName ;
		this->type			 = type ;

		// Default values :
		this->callback  	 = NULL ;
		this->readOnly  	 = false ;
		this->priority  	 = LOW_PRIORITY ;
		this->attributeValue = 0 ;
		this->id 			 = 0 ;
	}

	inline void set( int value )
	{
	    // update the value
		* attribute  = value ;

		// notify the tracker of the local change
		if( tracker != NULL ){
			tracker->attributeChanged( id ) ;
		}
	}
	
public:

	// Name provided for this attribute to the Host (as provided to constructor)
	inline const char * getName ()
	{
		return ( (const char *) this->name ) ;
	}
	// Group of this attribute (as provided to constructor)
	inline const char * getGroupName ()
	{
		return ( (const char *) this->groupName ) ;
	}
	// Type of this attribute (as provided to constructor)
	inline TargetAttributeType getType ()
	{
		return ( this->type ) ;
	}
	// Access rights : Defines if the attribute can be modified by the Host or not: default is read/write
	inline void setReadOnly ( const bool mode )
	{
		this->readOnly  = mode ;
	}
	inline bool isReadOnly ()
	{
		return ( this->readOnly ) ;
	}
	// Relative priority among attributes to be notified first to host upon change: default is low
	inline NotificationPriority getPriority ()
	{
		return ( this->priority ) ;
	}
	inline void setPriority ( const NotificationPriority priority )
	{
		this->priority = priority ;
	}
	// The value of the attribute
	inline int get ()
	{
		return ( * attribute ) ;
	}
	// Used by targetTracker to update attribute from the Host
	inline void _set( const int value )
	{
		if ( value > getMaxValue() )
		{
			Serial.print( "TARGET: ATTRIBUTE : " ) ; Serial.print( getName() ) ;
			Serial.print( "VALUE TOO BIG:" ) ; Serial.print( value ) ;
			Serial.print( ", MAX:" ) ; Serial.println( getMaxValue() ) ;	
		}
		else
		{
			* attribute  = value ;

			// Do we need to notify the client ?
			if ( callback != NULL ) callback () ;
		}
	}
	inline void _setId( const uint8_t id )
	{
		this->id  = id ;
	}
	inline const uint8_t getId ()
	{
		return ( (const uint8_t) id ) ;
	}
	// register user callback upon value changed by host
	void registerForValueChanged( void ( *callback ) ( void ) )
	{
		// store the user routine
		this->callback = callback ;
	}
	
	// register tracker
	void registerTracker( TargetTrackerInternal &tracker )
	{
		// store the link on the tracker
		this->tracker = & tracker ;

	}
	int getMaxValue ()
	{
	int maxTypeValue = 0 ;
	switch ( type )
		{
		case INT :
			maxTypeValue = INT16_MAX ;
			break ;
		case INT_1024 :
			maxTypeValue = UINT10_MAX ;
			break ;
		case INT_256 :
			maxTypeValue = UINT8_MAX ;
			break ;
		case BOOLEAN :
			maxTypeValue = 1 ;
			break ;
		default :
			maxTypeValue = -1 ;
			break ;
		}
		return ( maxTypeValue ) ;
	}

// Attribute coded as transmitted in Discovery messages 
uint8_t toString( char * buf )
	{
		uint8_t size ;
		
		// Convert the id to ascii and copy it 
		itoa ( getId(), buf, DECIMAL_BASE ) ;
		size = strlen( buf ) ;
		
		// Copy the name
		strncpy ( &buf[ size ], getName(), strlen ( getName() ) );
		size += strlen ( getName() ) ;
		
		// Copy the type
		buf[size++] = TYPE_SEPARATOR ;
		buf[size++] = getType() ;
		
		// Copy the acces rights, if not default value
		if ( isReadOnly() )
		{
			buf[size++] = ACCES_READ ;
		}
		// Convert the value to ascii and copy it 
		buf[size++] = VALUE_SEPARATOR ;
		itoa ( get(), &buf[ size ], 10 ) ;
		size += strlen( &buf[ size ] ) ;

		return ( size ) ;
	}
};
#endif /* TARGETTRACKERINTERNAL_H_ */
