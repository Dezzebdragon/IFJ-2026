import ifj26.*

def describe(v: Int | Unit): String =
  v match
    case n: Int => toStr(n)
    case _ => "none"

@main def main(): Unit =
  val a: Int | Unit = readIntMaybe()
  val b: Int | Unit = readIntMaybe()
  val ra = describe(a)
  val rb = describe(b)
  print(ra)
  print(" ")
  print(rb)
  print("\n")
