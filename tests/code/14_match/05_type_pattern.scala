import ifj26.*

def d(v: Int | String): String =
  v match
    case n: Int => "int"
    case t: String => t
    case _ => "?"

@main def main(): Unit =
  val a = d(5)
  val b = d("str")
  print(a)
  print(" ")
  print(b)
  print("\n")
