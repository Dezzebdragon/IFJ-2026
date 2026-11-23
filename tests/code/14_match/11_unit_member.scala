import ifj26.*

@main def main(): Unit =
  val v: Int | Unit = ()
  val r = v match
    case n: Int => "int"
    case u: Unit => "unit"
    case _ => "?"
  print(r)
  print("\n")
