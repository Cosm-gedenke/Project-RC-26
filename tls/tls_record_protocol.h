#ifndef TLS_RECORD_PROTOCOL_H
#define TLS_RECORD_PROTOCOL_H

// the MACAlgorithm that will be used for hashing 
#include <cstdint>
// 16384 = 2**14 according to [https://www.rfc-editor.org/info/rfc4346/#section-6.2.1]
const uint16_t FRAGMENTATION_MAX_BYTES = 16384;


//--------------------------------------------------
// The Record layer of the record protocol
// ------------------------------------------------- 
// this will be 1.1 pretty much always, Im not sure I will be implementing more versions

typedef enum {
  GenericStreamCipher,
  GenericBlockCipher,
} CipherSpec;


typedef struct {
  uint8_t major, minor;
} ProtocolVersion;


typedef enum {
  change_cipher_spec,
  alert, // what the fuck is this man
  handshake,
  application_data
} ContentType;

typedef struct {
  ContentType type;
  ProtocolVersion version;
  uint16_t length;
  uint16_t* fragment; // this size will always be it's own length
} TLSPlaintext;

// the compression functions will be initialized with default state information whenever a connection state is made active
// TODO if the decompression function encounters a fragment of tlsPlaintext that would decompress to a length in excess of FRAGMENTATION_MAX_BYTES it will throw a fatal error
typedef struct {
  ContentType type;
  ProtocolVersion version;
  uint16_t length;
  uint16_t* fragment;
} TLSCompressed;

typedef struct {
  ContentType type;
  ProtocolVersion version;
  uint16_t length;
  CipherSpec fragment;
}TLSCiphertext;
// --------------------------------------------------
// Connection states division of the record protocol(I know AI makes shit like this, THIS was however made by a human, totally, or maybe I prompted an AI to write this all out
// but that would be meaningless now would it? maybe AI is niahlistic, maybe it can actually fucking write words haha, or not.):
// --------------------------------------------------
//FIXME to implement: the sequence number of writes and reads of the respective state
typedef struct {
  uint64_t read_state;
  uint64_t write_state;
}SequenceNumber;

// FIXME to implement: the cipher state
typedef enum {
  b,
}CipherState;
//FIXME to implement: compression State
typedef enum {
  a,
}CompressionState;

typedef enum {
  null,
  md5,
  sha
} MACAlgorithm;

// the cipher type
typedef enum {
  stream,
  block,
} CipherType;

// the cipher algorithms utilized for the connection and bulk encryption
typedef enum {
  null,
  rc4,
  rc2,
  des,
  des3,
  des40,
  idea,
  aes
} BulkCipherAlgorithm;

// defines the state from which the connection is being established
typedef enum {
  server,
  client
} ConnectionEnd;

typedef struct {
  ConnectionEnd entity;
  BulkCipherAlgorithm bulk_cipher_algorithm;
  CipherType cipher_type;
  uint8_t key_size;
  uint8_t key_material_length;
  MACAlgorithm mac_algorithm;
  uint8_t hash_size;
  uint8_t compression_algorithm;
  uint8_t master_secret[48];
  uint8_t client_random[32];
  uint8_t server_random[32]; 
} SecurityParameters;

#endif
