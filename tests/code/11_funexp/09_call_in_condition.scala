import ifj26.*

def inc(x: Int): Int = x + 1

@main def main(): Unit =
  if inc(1) == 2 then
    print("ok\n")
