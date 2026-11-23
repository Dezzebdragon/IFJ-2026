import ifj26.*

def isEven(n: Int): Boolean =
  if n == 0 then
    return true
  else
    val m = n - 1
    return isOdd(m)

def isOdd(n: Int): Boolean =
  if n == 0 then
    return false
  else
    val m = n - 1
    return isEven(m)

@main def main(): Unit =
  val a = isEven(4)
  val b = isOdd(4)
  print(a)
  print(" ")
  print(b)
  print("\n")
