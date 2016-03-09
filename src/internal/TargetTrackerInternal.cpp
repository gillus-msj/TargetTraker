/*
 * TargetTrackerInternal.cpp
 *
 *  Created on: 23 juil. 2014
 *      Author: gilles
 */

#include "TargetTrackerInternal.h"

#ifdef CORE_ESP8266_FEATURES_H
// defined in Arduino, not on esp: create them just to compile
int __heap_start ;
int *__brkval = 0 ;
#endif

int freeRam () {
  extern int __heap_start, *__brkval; 
  int v; 
  return (int) &v - (__brkval == 0 ? (int) &__heap_start : (int) __brkval); 
}

//---------------------------------------------------------------------------
//                              TargetTrackerInternal
//---------------------------------------------------------------------------
// Init class attribut 
TargetTrackerInternal * TargetAttributeInternal::tracker  = NULL ;

// Constructor
TargetTrackerInternal::TargetTrackerInternal ( const char * targetName, uint8_t maxNbAttributeInUpdateMsg , bool timeTagging ){
	// initialization
	this->targetName	 			= targetName ;
	this->nbOfAttributes 			= 0 ;
	this->attributeListModified 	= false ;
	this->hostMsgLength 			= 0 ;
	this->waitingForSOM	 			= true ;
	this->maxNbAttributeInUpdateMsg	= maxNbAttributeInUpdateMsg ;
	this->timeTagging				= timeTagging ;
	this->timeTag						= 0 ;
	this->lastNotifyTime			= millis() ;
	this->hostMsgBuffer [ 20 ] 		= 0 ;
}

// Called to register an attribute
void TargetTrackerInternal::add( TargetAttributeInternal & targetAttribute, void (*callback) ( void ) )
{
	// Register ourself to the attribute
	targetAttribute.registerTracker( * this ) ;

	// Store the user callback
	targetAttribute.registerForValueChanged( callback ) ;

	// Does this attribute have a group ?
	if ( strcmp( targetAttribute.getGroupName(), NO_GROUP ) != 0 )
	{
		// Is the group already known ?
		bool groupFound = false ;
		for ( uint8_t attributeId = 0 ; attributeId < nbOfAttributes ; attributeId ++ )
		{
			TargetAttributeInternal & storedAttribute = *attributes[ attributeId ] ;

			if ( strcmp( targetAttribute.getGroupName(), storedAttribute.getName() ) == 0 )
			{
				groupFound = true ;
			}
		}
		// If new group, create and add the attribute group
		if ( ! groupFound )
		{
			TargetAttributeInternal * groupAttribute = new TargetAttributeInternal( targetAttribute.getGroupName() ) ;
			// give this group a unique attributeId
			uint8_t id = nbOfAttributes ++;
				
			// Store it in the attribute array
			attributes[ id ] = groupAttribute ;
			changedAttributes [ id ] = false ;

			// Give the group its id
			groupAttribute->_setId( id ) ;
		}
	}
	// give this attribute a unique id
	uint8_t id = nbOfAttributes ++ ;

	// Store it in the attribute array
	attributes[ id ] = & targetAttribute ;
	changedAttributes [ id ] = false ;

	// Remenber that we have to let the Host know about this new attribute
	attributeListModified = true ;

	// Give the attribute its id
	targetAttribute._setId( id ) ;
}

// Called when an attribute has been changed locally
void TargetTrackerInternal::attributeChanged( uint8_t id )
{
	// Do nothing if this attribute already change since last process() call
	if ( changedAttributes [ id ] == false )
	{
		// remenber which attribute has changed :Store it in the corresponding priority stack
		if ( attributes[ id ]->getPriority() == LOW_PRIORITY )
		{
			modifiedAttributeIdLowPrioStack.Push( id ) ;
		}
		else
		{
			modifiedAttributeIdHighPrioStack.Push( id ) ;
		}
	changedAttributes [ id ] = true ;
	}
}

// Called regularly to perform TargetTracker activities
bool TargetTrackerInternal::process( void )
{
	// Check for host's commands
	processHostCommands() ;

	// check if attributes were added / suppressed since last call
	if ( attributeListModified )
	{
		// Need to give to the Host the new attribute list
		sendDiscoverMessage() ;
	}
	// Notify Host of attribute value changes, if any and if it is time
	  unsigned long currentTime = millis();
	  if( currentTime - lastNotifyTime > NOTIFY_MINI_INTERVAL ) {
		  lastNotifyTime = currentTime; 
		  
		  notifyHost() ;
	  }
	// tell user if still work to do
	return ( ( ! modifiedAttributeIdLowPrioStack.isEmpty() ) ||
			( ! modifiedAttributeIdHighPrioStack.isEmpty() ) ) ;
}

// Check if we receive message(s) from Host
void TargetTrackerInternal::processHostCommands( void )
{
	uint8_t nbBytesRead = Serial.available() ;
	char inputBuf[ nbBytesRead ] ;

	Serial.readBytes( inputBuf , nbBytesRead ) ;

	for ( uint8_t i = 0 ; i < nbBytesRead ; i++ )
	{
		if ( inputBuf[ i ] == SOM ) {

			// Start of message found
			waitingForSOM = false ;

			// forget what may have received
			hostMsgLength = 0 ;
		}
		else if ( inputBuf[ i ] == EOM )
		{
			// End of message found, was it expected ?
			if ( ! waitingForSOM )
			{
				// we got a complete message
				if ( hostMsgLength > 0 )
				{
					// Store the EOM
					hostMsgBuffer [ hostMsgLength ++ ] = EOM ;

					processHostCommand () ;
				}
				// Look for the next message
				waitingForSOM = true ;
			}
		}
		else if ( ! waitingForSOM )
		{
			// Store what is received in the message buffer
			hostMsgBuffer [ hostMsgLength ++ ] = inputBuf[ i ] ;
		}
	}
}

// We receive a message from the Host : take care of it
void TargetTrackerInternal::processHostCommand( void )
{
	uint8_t index = 0 ;
	int lineRate ;
	
	switch ( hostMsgBuffer[ index++ ] )
	{
	case DISCOVERY_MSG :

		Serial.println("DISCOVERY_MSG RECEIVED") ;
		// Discovery message requested, send it !
		sendDiscoverMessage() ;
		break ;

	case UPDATE_MSG :

		// Update message received, read it and update attributes
		parseUpdateMessage( & hostMsgBuffer[ index ] ) ;
		break ;

	case LINE_RATE_MSG :
		
		Serial.println("LINE_RATE_MSG RECEIVED") ;
		// Get the rate
		lineRate = parseRateChangeMessage( & hostMsgBuffer[ index ] ) ;
		// Change the line rate to the specified rate
		if ( lineRate != -1 )
		{
			Serial.flush() ;
			Serial.end() ;
			delay( 500 ) ;
			Serial.begin( lineRate ) ;
			delay( 500 ) ;
		}
		break ;

	case RESET_MSG :
		
		Serial.println("RESET_MSG RECEIVED") ;
		softwareReboot() ;
		break ;

	default :

		Serial.println("UKNOWN MSG RECEIVED") ;
		// no comprende..habla targetTracker ?
		break ;
	}
}
void TargetTrackerInternal::sendDiscoverMessage( void )
{
		char discoverMsgBuf [ DISCOVERY_MSG_SIZE ] ;

		int size = getDiscoverMessage( discoverMsgBuf ) ;
		sendToHost( (uint8_t *) discoverMsgBuf, size ) ;

		// prevent from sending a second discovery msg for nothing
		attributeListModified = false ;
		
		// We have notified all value changes, show it
		modifiedAttributeIdHighPrioStack.clear() ;
		modifiedAttributeIdLowPrioStack.clear() ;
		for ( uint8_t attributeId = 0 ; attributeId < nbOfAttributes ; attributeId ++ )
		{
			changedAttributes [ attributeId ] = false ;
		}
}
//	TARGET TO HOST DISCOVERY MESSAGE
// 		<SOM><DISCOVERY><target name><TARGET_NAME_SEPARATOR>[< TIMETAG_SEPARATOR > <time tag>]<attributes><EOM>
// 		target id		::= 1 char in range {0-9}.  THIS VERSION (MONO TARGET) : fixed to zero
//		target name		::= ascii chars, immediatly following the target id
//		time tag		::= absolute time tag (ascii chars)
//		attributes		::= < attribute > | < multiAttribute > [ ATTRIBUTES_SEPARATOR < attributes > ]
//		multiAttribute  ::= < multiAttribute name > MULTI_ATTRIBUTE_SEPARATOR < attribute > [ MULTI_ATTRIBUTE_SEPARATOR < attribute > ] 
//		attribute      	::= < Attribute name > [ < attributeType > ] VALUE_SEPARATOR < value >
//		attributeType   ::= %[B|I|S|C|R|W]* 
int TargetTrackerInternal::getDiscoverMessage( char * buf )
{
	int size = 0 ;
	buf[size++] = SOM ;
	buf[size++] = DISCOVERY_MSG ;
	
	Serial.print( "RAM AVAILABLE: " ) ;
	Serial.println( freeRam() ) ;
	
	strcpy ( &buf[size], targetName );
	size += strlen ( targetName ) ;
	buf[size] = TARGET_NAME_TERMINATOR ;
	
	//insert time tag if requested
	if ( timeTagging )
	{
		// points after TARGET_NAME_TERMINATOR
		size++ ;

		// init the time tagging : UPDATE_MSG will only carry the delta from the DISCOVERY_MSG time tag ref
		timeTag = millis() ;

		// Convert it to ascii string
		ltoa ( timeTag , &buf[size] , DECIMAL_BASE ) ;

		// points on the last digit of time tag (increment is done in the loop below)
		size += strlen ( &buf[size] ) ;

		// Insert the separator
		buf[size] = TIMETAG_SEPARATOR ;

	}
	// Add all attributes
	for ( uint8_t attributeId = 0 ; attributeId < nbOfAttributes ; attributeId ++ )
	{		
		TargetAttributeInternal & targetAttribute = *attributes[ attributeId ] ;
		
		// Single attribute ?
		if ( strcmp( targetAttribute.getGroupName(), NO_GROUP ) == 0 )
		{
			size++ ;
			// Add it to the discover message
			size += targetAttribute.toString( &buf[size] ) ;
			buf[size] = ATTRIBUTE_SEPARATOR ;
		}
		// Attribute Group ?
		else if ( strcmp( targetAttribute.getName(), targetAttribute.getGroupName() ) == 0 )
		{
			size++ ;
			// Copy the group Id
			itoa( attributeId, &buf[size], DECIMAL_BASE ) ;	
			size += strlen( &buf[size] ) ;
			
			// Copy the group Name
			strcpy ( &buf[size], targetAttribute.getName() ) ;	
			size += strlen( targetAttribute.getName() ) ;
			
			// Add all sub-attribute of this group to the discover message
			for ( uint8_t subId = attributeId + 1 ; subId < nbOfAttributes ; subId ++ )
			{
				TargetAttributeInternal & subAttribute = *attributes[ subId ] ;

				if ( strcmp( subAttribute.getGroupName(), targetAttribute.getGroupName() ) == 0 )
				{
					buf[size++] = SUB_ATTRIBUTE_SEPARATOR ;
					size += subAttribute.toString( &buf[size] ) ;	
				}
			}
			buf[size] = ATTRIBUTE_SEPARATOR ;
		}			
	}

	// remove last ATTRIBUTE_SEPARATOR and use the message terminator instead
	buf[size++] = EOM ;
	// put a string terminator AFTER the end of the message so we can print it as a string..
	buf[size] = '\0' ;		

	return size ;
}
// Notify Host that an attribute has changed its value
void TargetTrackerInternal::notifyHost( void )
{
	unsigned long timeTagDelta ;
	int id = -1 ;
	char buf [ UPDATE_MSG_SIZE ] ;
	uint8_t size = 0 ;
	uint8_t nbAttribute = 0 ;

	
	// Check if Serial line has not too much to transfer
	// TODO...
	
	// While there is something to notify and we did not reach the max size for update message
	while ( ( ( ! modifiedAttributeIdHighPrioStack.isEmpty() ) || ( ! modifiedAttributeIdLowPrioStack.isEmpty() ) ) &&
			( nbAttribute < maxNbAttributeInUpdateMsg ) )
	{
		// Is there any high priority attribute to notify ?
		if ( ! modifiedAttributeIdHighPrioStack.isEmpty() )
		{
			id = modifiedAttributeIdHighPrioStack.Pop() ;
		}
		// Is there any low priority attribute to notify ?
		else if ( ! modifiedAttributeIdLowPrioStack.isEmpty() )
		{
			id = modifiedAttributeIdLowPrioStack.Pop() ;
		}
		// insert header of the UPDATE_MSG
		if( ++nbAttribute == 1 ){
			buf[size++] = SOM ;
			buf[size++] = UPDATE_MSG ;

			//insert time tag if requested
			if ( timeTagging )
			{
				// time tagging : delta from the DISCOVERY_MSG
				timeTagDelta = millis() - timeTag ;

				// Convert it to ascii string
				ltoa ( timeTagDelta , &buf[size] , DECIMAL_BASE ) ;

				// points on the last digit of time tag
				size += strlen ( &buf[size] ) ;

				// Insert the separator
				buf[size++] = TIMETAG_SEPARATOR ;
			}
		}
		// put a separator between attribute, except before the first
		else
		{
			buf[size++] = ATTRIBUTE_SEPARATOR ;
		}
		// Show we have notified the host of this change 
		changedAttributes [ id ] = false ;
		
		// add the attribute to the update message

		// Convert the id to ascii and write it
		itoa ( id, &buf[size], DECIMAL_BASE ) ;
		size += strlen( &buf[size] ) ;

		buf[size++] = VALUE_SEPARATOR ;
		    
		// Convert the value to ascii and write it
		itoa ( (*attributes[ id ] ).get(), &buf[size], DECIMAL_BASE ) ;
		// remove the null terminating due to value string
		size += strlen( &buf[size] ) ;
	}

	if ( nbAttribute != 0 )
	{
		// terminate the message
		buf[size++] = EOM ;

		sendToHost ( (uint8_t *) &buf[0], size ) ;
	}
}
// Parsing Update Message : "@U" already read.
//		<SOM><UPDATE><target id><attribute id><VALUE_SEPARATOR><attribute value>   
//		    [ATTRIBUTES_SEPARATOR<attribute id><VALUE_SEPARATOR><attribute value>]*
//			<EOM> 
//
//	attribute id ::= multi char, correspond to the position of the attribute in the discovery message, starting at id = 0.
// 	attribute value	::= value in ascii (every char in [0-9], space allowed).
void TargetTrackerInternal::parseUpdateMessage( char * buf )
{
	char * token ;
	uint8_t attributeId ;
	int attributeValue ;
	
	// Get the first id
	token = strtok ( buf, SEPARATORS_STR ) ;

	while ( token != NULL )
	{
		// Convert the id to integer
		attributeId = atoi ( token ) ;

		// get the value 
		token = strtok ( NULL, SEPARATORS_STR ) ;

		if ( token != NULL )
		{
			// Convert the value to integer
			attributeValue = atoi ( token ) ;

			if ( attributeId < nbOfAttributes )
			{
				TargetAttributeInternal & targetAttribute = *attributes[ attributeId ] ;
				targetAttribute._set( attributeValue ) ;	
			}
			
			// Get next id, if any
			token = strtok ( NULL, SEPARATORS_STR ) ;
		}
	}	
}
int TargetTrackerInternal::parseRateChangeMessage( char * buf )
{
	int lineRate = -1 ;
	char * token = strtok ( buf, EOM_STR ) ;
	if ( token != NULL )
	{
		// Convert the rate to integer
		lineRate = atoi ( token ) ;
	}		
	return ( lineRate ) ;
}
// softwareReboot : 	<SOM><RESET><EOM>  
void TargetTrackerInternal::softwareReboot()
{
	// Set the watchdog to blow up in 15 ms
	wdt_enable( WDTO_15MS ) ;
	
	// Wait for armaggedon 
	while( true )
	{
	}
}
void TargetTrackerInternal::sendToHost( uint8_t * buf, int length )
{
	if ( length < Serial.availableForWrite() )
	{
		Serial.write ( buf, length ) ;
	}
	else
	{
		Serial.print( "availableForWrite(): " );
		Serial.println( Serial.availableForWrite()  );

		Serial.write ( buf, length ) ;
	}
}
//uint8_t TargetTrackerInternal::getChecksum( char * buf, uint8_t length )
//{
//	uint_8 sum = 0 ;
//	for ( uint8_t i = 0 ; i < length ; i++ ) 
//	{
//		sum += buf [ i ] ;
//	}
//	return sum ;
//}

