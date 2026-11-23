import ifj26.*

def fact(n: Int): Int =
  if n <= 1 then
    return 1
  else
    val prev = n - 1
    val sub = fact(prev)
    return n * sub

@main def main(): Unit =
  val r = fact(5)
  print(r)
  print("\n")
