# DNS Cache with Polymorphism

A C++ implementation of a DNS resolver with multiple cache eviction policies and distributed DNS storage, built using inheritance and polymorphism.

## Overview

This program extends DNS caching with a full class hierarchy. Cache eviction strategies (LRU, LFU, LIFO) and DNS storage backends (single file, distributed, enhanced distributed) are implemented as subclasses, demonstrating virtual dispatch and the open/closed principle.

## Class Hierarchy

### DNS Managers
| Class | Description |
|---|---|
| `DNSManager` | Base class — reads/writes a single `dns.txt` file |
| `DistributedDNSManager` | Routes domains to `dns1.txt`, `dns2.txt`, or `dns3.txt` based on first letter (A–I, J–R, S–Z) |
| `EnhancedDistributedDNSManager` | Extends distributed — searches all files on miss, places new entries in the least-loaded file |

### Cache Managers
| Class | Eviction Policy |
|---|---|
| `CacheManager` (abstract) | Base class with pure virtual `evict()` |
| `LRUCacheManager` | Evicts the **Least Recently Used** entry (tail of list) |
| `LFUCacheManager` | Evicts the **Least Frequently Used** entry (lowest `frequency` counter) |
| `LIFOCacheManager` | Evicts the **most recently inserted** entry (head of list) |

## Key Concepts

- Virtual functions allow `CacheManager` to call the correct `evict()` and `onHit()` at runtime
- `DNSManager*` pointer in `CacheManager` enables any DNS backend to be swapped in without changing cache logic
- `EnhancedDistributedDNSManager` searches all partition files as a fallback when the expected file doesn't contain the domain

## Demonstrations in `main()`

1. Basic DNS + LRU
2. Basic DNS + LFU
3. Basic DNS + LIFO
4. Distributed DNS + LRU
5. Enhanced Distributed DNS + LFU

## DNS File Format

```
www.google.com=8.8.8.8
www.apple.com=17.253.144.10
```

## Build & Run

```bash
g++ -std=c++11 -o dns_poly assignment3.cpp
./dns_poly
```
