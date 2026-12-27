# Distributed Key-Value Store

## Core design

- **Replication**: leaderless replication using quorum reads and writes, with read-repair for stale reads. Prefer
  consistency to availability (error when quorum is not satisfied, instead of hinted handoff).

- **Partitioning**: a consistent hashing ring with virtual nodes. Each key is stored on the next K distinct nodes
  clockwise (its "preference list").

- **Membership**: start with a static config in memory, later move to a custom config file.

- **Storage**: an in-memory hash table per node. Stretch goal: an append-only log for persistence.

- **Concurrency**: a single-threaded epoll/poll loop on TCP sockets.

- **Client**: CLI client for interfacing with the system.

- **Language**: C++, shared library for protocol parsing.

- **References**: https://www.beej.us/guide/bgnet/pdf/bgnet_a4_c_2.pdf, UNIX Network Programming book, Designing
  Data-Intensive Applications

## Protocol design

Binary protocol for inter-node communication.

```
 0                  1                  2                  3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Magic=0x67  |    Version    | Op=(REPL_)GET |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+               +
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                                                               |
+                                                -+-+-+-+-+-+-+-+
|              Request ID (UUIDv4)              |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Key length  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
:                              Key                              :
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

```
 0                  1                  2                  3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Magic=0x67  |    Version    | Op=(REPL_)PUT |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+               +
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                                                               |
+                                                -+-+-+-+-+-+-+-+
|              Request ID (UUIDv4)              |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+               +
|                                                               |
+                                                -+-+-+-+-+-+-+-+
|                   Timestamp                   |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Key length  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
:                              Key                              :
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|          Value length         |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
:                             Value                             :
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

```
 0                  1                  2                  3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Magic=0x67  |    Version    | Op=(REPL_)DEL |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+               +
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                                                               |
+                                                -+-+-+-+-+-+-+-+
|              Request ID (UUIDv4)              |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+               +
|                                                               |
+                                                -+-+-+-+-+-+-+-+
|                   Timestamp                   |               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Key length  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
:                              Key                              :
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

```
 0                  1                  2                  3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Magic=0x67  |    Version    |     Op=RET    |     Status    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                      Request ID (UUIDv4)                      |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|          Value length         |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
:                             Value                             :
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

```
 0                  1                  2                  3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|   Magic=0x67  |    Version    |  Op=REPL_ACK  |     Status    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                      Request ID (UUIDv4)                      |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                                                               |
+                                                               +
|                       Write ID (UUIDv4)                       |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                                                               |
+                                                               +
|                           Timestamp                           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|          Value length         |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
:                             Value                             :
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

### Version (8 bits)

Protocol version number.

### Op (8 bits)

| Value | Name     | Description                                                                                 | Communication direction |
|:------|:---------|:--------------------------------------------------------------------------------------------|-------------------------|
| 0x00  | GET      | Get the specified key's value.                                                              | Client to Coordinator   |
| 0x01  | PUT      | Sets the given key to the given value.                                                      | Client to Coordinator   |
| 0x02  | DEL      | Deletes the given key.                                                                      | Client to Coordinator   |
| 0x03  | RET      | Returns the value of the given key.                                                         | Coordinator to Client   |
| 0x04  | REPL_GET | Get the specified key's value.                                                              | Coordinator to Replica  |
| 0x05  | REPL_PUT | Sets the given key to the given value.                                                      | Coordinator to Replica  |
| 0x06  | REPL_DEL | Deletes the given key.                                                                      | Coordinator to Replica  |
| 0x07  | REPL_ACK | Acknowledgment of `REPL_GET/_PUT/_DEL` request. Can return a value from `REPL_GET` request. | Replica to Coordinator  |

### REPL_ACK content per request type

| Answers               | Valid Status                            | Timestamp / Write ID                   | Value            |
|-----------------------|-----------------------------------------|----------------------------------------|------------------|
| `REPL_GET`            | `OK`, `NOT_FOUND`, `TOMBSTONE`, `ERR_*` | stored version (zeros for `NOT_FOUND`) | present iff `OK` |
| `REPL_PUT`/`REPL_DEL` | `OK`, `ERR_*`                           | stored version *after* applying        | empty            |

### Request ID (128 bits)

Request ID generated using UUIDv4.

### Write ID (128 bits) - only for `REPL_ACK`

Request ID that stored the value. Required for conflict resolution during read repair. Used together with `timestamp` as
the version of the stored write - see [Write versions](#write-versions).

### Timestamp (64 bits)

Milliseconds since UNIX epoch.

### Key length (8 bits)

Length of the key field in bytes. Empty key is not valid.

### Key

Key content. Must be a valid string.

### Value length (16 bits)

Length of the value field in bytes. Empty value is valid.

### Value

Value content. Can be any binary sequence of data. It's up to the application to enforce the value schema.

### Status (8 bits)

| Value | Name            | Description                                           | Used in       |
|-------|-----------------|-------------------------------------------------------|---------------|
| 0x00  | OK              | The request succeeded.                                | RET, REPL_ACK |
| 0x01  | NOT_FOUND       | Key was not found.                                    | RET, REPL_ACK |
| 0x02  | TOMBSTONE       | Key was deleted earlier.                              | REPL_ACK      |
| 0x03  | ERR_NO_QUORUM   | No quorum: cannot proceed while ensuring consistency. | RET           | 
| 0x04  | ERR_BAD_REQUEST | Request was malformed.                                | RET, REPL_ACK |
| 0x05  | ERR_UNKNOWN     | An unknown error occurred.                            | RET, REPL_ACK |

## Example sequence diagrams

### Insert value

```mermaid
sequenceDiagram
    autonumber
    participant Cl as Client
    participant B as Node B (coordinator + replica)
    participant C as Node C (replica)
    participant D as Node D (replica)
    Note over Cl: hash key, build preference list [B, C, D]<br/>generate request_id (UUIDv4) + timestamp
    Cl ->> B: PUT key, value, request_id, timestamp
    B ->> B: apply locally if (timestamp, request_id) is newer (1 ack)
    par fan out
        B ->> C: REPL_PUT key, value, request_id, timestamp
    and
        B ->> D: REPL_PUT key, value, request_id, timestamp
    end
    C -->> B: REPL_ACK (Status=OK, Write ID, Timestamp)
    Note over B: local + C = 2 acks = W, quorum reached
    B -->> Cl: RET (Status=OK, request_id)
    D -->> B: REPL_ACK (Status=OK) arrives late, counted but not awaited
```

### Get value (with read repair)

```mermaid
sequenceDiagram
    autonumber
    participant Cl as Client
    participant B as Node B (coordinator + replica)
    participant C as Node C (replica)
    participant D as Node D (replica, stale)
    Note over Cl: hash key, build preference list [B, C, D]<br/>generate request_id (UUIDv4)
    Cl ->> B: GET key, request_id
    B ->> B: read local copy (1 reply)
    par fan out
        B ->> C: REPL_GET key, request_id
    and
        B ->> D: REPL_GET key, request_id
    end
    C -->> B: REPL_ACK (Status=OK, Write ID w2, Timestamp t2, Value)
    Note over B: local + C = 2 replies = R<br/>newest version is (t2, w2)<br/>request state is kept for D's reply
    B -->> Cl: RET (Status=OK, Value)
    D -->> B: REPL_ACK (Status=OK, Write ID w1, Timestamp t1, Value) arrives late
    Note over B: (t1, w1) is older than (t2, w2), so D is stale
    B ->> D: REPL_PUT key, value, request_id = w2, timestamp = t2 (read repair)
    D -->> B: REPL_ACK (ignored, repair is fire-and-forget)
```

## Write versions

Every write (`PUT` or `DEL`) has a version that decides which of two conflicting writes wins. This is unrelated to
the protocol `Version` header field.

### Definition

The version of a write is the pair `(Timestamp, Request ID)` taken from the client's `PUT`/`DEL`. In `REPL_ACK` the same
pair is reported as `(Timestamp, Write ID)`.

Versions are totally ordered:

1. Compare `Timestamp` as an unsigned 64-bit integer.
2. If equal, compare the Request ID / Write ID as an unsigned 128-bit big-endian integer (equivalent to bytewise
   comparison of the 16 bytes).

Two versions are equal only if they belong to the same write, i.e. a retry or a read-repair copy.

### Assignment (client)

The client picks the `Timestamp` once, when it first issues the operation, and generates a fresh Request ID. Every
retry reuses both unchanged, regardless of which node it is sent to. Regenerating the timestamp on retry would create
a new version and break idempotency.

### Propagation (coordinator)

The coordinator never assigns or modifies versions. `REPL_PUT` and `REPL_DEL` propagate the client's `Timestamp` and
Request
ID without changes.

### Applying a write (replica)

On `REPL_PUT` or `REPL_DEL` with incoming version `v_in`, and `v_cur` being the version of what the replica currently
stores
for the key:

| Condition       | Action                                                              |
|-----------------|---------------------------------------------------------------------|
| `v_in > v_cur`  | Store the value (`PUT`) or a tombstone (`DEL`) with version `v_in`. |
| `v_in <= v_cur` | Discard; stored state is unchanged.                                 |

In both cases the replica replies `REPL_ACK`. An ACK means "this replica holds this write or a newer one", so a
duplicate (`v_in == v_cur`) or superseded (`v_in < v_cur`) write is acknowledged, not rejected.

#### Deleting

A `DEL` is a regular
write: a tombstone competes with values under the same ordering, so a newer `PUT` replaces a tombstone and a newer `DEL`
replaces a value.

### Counting write acknowledgments (coordinator)

The coordinator counts a replica toward `W` only if it receives a `REPL_ACK` with `Status=OK` for that write. A
`REPL_ACK`
carrying an `ERR_*` status is a failed attempt and is not counted, exactly like a replica that never answers.
Acknowledgments are counted per distinct replica, not per frame: a retry or a duplicate can make the same node send more
than one `REPL_ACK` with the same Request ID, and the coordinator records at most one per node. When the coordinator is
itself in the preference list, its own local apply counts as one acknowledgment. Once `W` distinct replicas have
acknowledged, the coordinator replies `RET` with `Status=OK`. If `W` cannot be reached, because enough replicas returned
errors or the timeout expired, it replies `RET` with `Status=ERR_NO_QUORUM`. A `REPL_ACK` whose Request ID matches no
pending request, such as a late reply or a read-repair acknowledgment, is ignored.

### Reading (coordinator)

The coordinator collects all replies and selects the reply with the highest version, `NOT_FOUND` counts as `(0, 0)`. If
at least `R` replies cannot be collected, because enough replicas returned
errors or the timeout expired, it replies `RET` with `Status=ERR_NO_QUORUM`.

### Read repair (coordinator)

For every replica whose reply version is lower than the winner's, the coordinator sends a `REPL_PUT` (or `REPL_DEL` if
the winner is a tombstone) with the winner's `Timestamp` and Write ID as the Request ID. Repair is fire-and-forget: the
coordinator does not wait for it.

### Clock mismatch

Timestamps come from client clocks (milliseconds). A client whose clock runs behind can lose to earlier writes from
other clients, and one running ahead can shadow later ones. This is accepted behavior for the last-write-wins (LWW)
strategy.
