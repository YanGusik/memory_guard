# memory_guard

PHP extension for automatic RSS memory monitoring. Throws `MemoryLimitException` when the limit is exceeded — no manual checks needed.

## Why not `memory_get_usage()`?

`memory_get_usage()` only tracks memory allocated through Zend. In async environments (Swoole, RoadRunner, true_async) coroutines and event loops allocate memory outside of Zend — so `memory_get_usage()` lies.

`memory_guard` reads `/proc/self/status` → `VmRSS` — the real RSS reported by the OS.

## Requirements

- PHP 8.0+
- Linux (ONLY LINUX systems)

## Installation

```bash
git clone https://github.com/yangusik/memory_guard
cd memory_guard
phpize
./configure --enable-memory_guard
make
make install
```

Add to `php.ini`:
```ini
extension=memory_guard
```

## API

```php
MemoryGuard::watch('128MB');  // start monitoring, set limit
MemoryGuard::current();       // current RSS in bytes
MemoryGuard::stop();          // stop monitoring
```

Supported units: `B`, `KB`, `MB`, `GB`.

## Usage

```php
MemoryGuard::watch('128MB');

// MemoryLimitException is thrown automatically — no manual checks needed
$result = processHeavyData($data);
```

```php
try {
    MemoryGuard::watch('128MB');
    // ... your code
} catch (MemoryLimitException $e) {
    echo $e->getMessage();   // "Memory limit exceeded: 134217728 bytes used, limit 134217728 bytes"
    echo $e->currentBytes;   // actual RSS in bytes
    echo $e->limitBytes;     // configured limit in bytes
}
```

## Laravel Horizon

Horizon's built-in `memory` option uses `memory_get_usage()` which is inaccurate in async workers. With `memory_guard` you get real RSS monitoring:

```php
// In your worker or job base class
protected function bootMemoryGuard(): void
{
    $limitMb = config('horizon.memory_limit', 128);
    MemoryGuard::watch("{$limitMb}MB");
}
```

## How it works

The extension hooks into `zend_execute_ex` and `zend_execute_internal` — the two function call dispatchers in the Zend engine. On each call it reads RSS from `/proc/self/status` and throws `MemoryLimitException` if the limit is exceeded.

After an exception is thrown, monitoring stops automatically. Call `watch()` again to re-enable.

## License

MIT
