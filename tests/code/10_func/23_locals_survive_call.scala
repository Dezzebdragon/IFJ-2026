import ifj26.*

def sumDown(n: Int): Int =
  if n == 0 then
    return 0
  else
    val local = n
    val m = n - 1
    val rest = sumDown(m)
    return local + rest

@main def main(): Unit =
  val r = sumDown(5)
  print(r)
  print("\n")
