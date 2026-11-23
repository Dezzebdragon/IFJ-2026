import ifj26.*

def inc(x: Int): Int = x + 1

@main def main(): Unit =
  var i = 0
  while inc(i) < 4 do
    i = inc(i)
  print(i)
  print("\n")
