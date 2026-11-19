import ifj26.*

def add(x: Int, y: Int): Int = x + y

@main def main(): Unit =
  val a = 1
  val n = readInt()
  val r = add(1, a * 2) + add(a, a)
  print(toStr(add(1, 2)))
