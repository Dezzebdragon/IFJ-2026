import ifj26.*

@main def main(): Unit =
  val x = 1
  x match
    case 1 => print("one\n")
    case _ => print("other\n")
