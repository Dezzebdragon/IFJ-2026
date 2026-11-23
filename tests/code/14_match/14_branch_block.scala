import ifj26.*

@main def main(): Unit =
  val x = 4
  val r = x match
    case n: Int if n > 3 =>
      val doubled = n * 2
      doubled + 1
    case _ => 0
  print(r)
  print("\n")
