# Rufy

Rufy is an interpreted programming language built from scratch in C.  
It is designed to be simple, expressive, and easy to experiment with while providing familiar constructs for everyday programming.

---

## Example

```rufy
import { print } from "std/io";

fn factorial(n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

print(factorial(5)); // 120
