# Distributed Key-Value Store

## Core design

- Placement: a consistent hashing ring with virtual nodes. Each key is stored on the next K distinct nodes clockwise
  (its "preference list").

- Membership: start with a static config in memory, later move to a custom config file. Maybe add heartbeats over UDP,
  marking a node suspected-down after a few missed beats.

- Storage: an in-memory hash table per node (chaining is simplest). An append-only log for persistence is optional.

- Concurrency: a single-threaded epoll/poll loop on one non-blocking UDP socket, with a table of pending requests and
  timeouts. This avoids locking bugs and is plenty fast for a project.

- CLI client for interfacing with the kv store.

- Language: C++

- References: https://www.beej.us/guide/bgnet/pdf/bgnet_a4_c_2.pdf, UNIX Network Programming book, Designing
  Data-Intensive Applications
