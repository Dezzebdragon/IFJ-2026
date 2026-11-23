import ifj26.*

def d(v: Int | String): Int =
  v match
    case n: Int => n * 2
    case _ => 0

@main def main(): Unit =
  val r = d(21)
  print(r)
  print("\n")
