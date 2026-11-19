import ifj26.*

@main def main(): Unit =
  val a = 1
  val r = a match
    case -1 => 10
    case 2 => 20
    case _ =>
      print(a)
      30
